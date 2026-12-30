/* The night stop: the road waits while the player picks how the company
   spends the dark. The panel is read from the saved journey, so a reloaded
   game asks the same question again. A shared world rests by itself. */

enum { NIGHT_CAMP, NIGHT_SUPPER, NIGHT_LODGE, NIGHT_DRIVE, NIGHT_CHOICES };

static bool NightStopOpen(const CcSim *sim, ClientView view)
{
    return view == VIEW_LOCAL && !CcCoopClientActive() &&
        sim->mine.phase == CC_MINE_NONE &&
        CcSimJourneyStop(sim) == CC_JOURNEY_STOP_OVERNIGHT;
}

static bool NightChoiceEnabled(const CcSim *sim, int32_t choice)
{
    if (choice == NIGHT_SUPPER) return CcSimCampSupperAvailable(sim);
    if (choice == NIGHT_LODGE)
        return CcSimJourneyRoadHouseAvailable(sim) && sim->player.coins >=
            CcSimRoadHouseCost(sim, sim->journey.route_id);
    return true;
}

static Rectangle NightStopPanel(void)
{
    float width = fminf(600.0f, (float)GetScreenWidth() - 32.0f);
    float height = 376.0f;
    return (Rectangle){((float)GetScreenWidth() - width) * 0.5f,
        fmaxf(8.0f, ((float)GetScreenHeight() - height) * 0.5f),
        width, height};
}

static Rectangle NightChoiceBounds(int32_t choice)
{
    Rectangle panel = NightStopPanel();
    return (Rectangle){panel.x + 24.0f, panel.y + 66.0f + 74.0f * (float)choice,
                       panel.width - 48.0f, 44.0f};
}

static Rectangle NightMenuBounds(void)
{
    Rectangle panel = NightStopPanel();
    return (Rectangle){panel.x + panel.width - 134.0f, panel.y + 14.0f,
                       110.0f, 42.0f};
}

static CcCommand NightChoiceCommand(int32_t choice)
{
    return (CcCommand){
        .kind = choice == NIGHT_LODGE ? CC_COMMAND_LODGE_ROAD_HOUSE :
                choice == NIGHT_DRIVE ? CC_COMMAND_PRESS_ON :
                                        CC_COMMAND_MAKE_CAMP,
        .amount = choice == NIGHT_SUPPER ? CC_CAMP_WITH_SUPPER : 0};
}

/* Holds the road until the company settles the night. */
static bool HandleNightStopInput(CcJournal *journal, CcSim *sim,
                                 LocalState *local, ClientView *view,
                                 char *message, size_t message_capacity)
{
    if (!NightStopOpen(sim, *view)) return false;
    local->travel_fast_forward = false;
    if (ClientKeyPressed(KEY_ESCAPE) || AdventureHit(NightMenuBounds())) {
        local->pause_return_view = *view;
        *view = VIEW_PAUSE;
        return true;
    }
    for (int32_t choice = 0; choice < NIGHT_CHOICES; ++choice) {
        bool picked = ClientKeyPressed(KEY_ONE + choice) ||
            (choice == NIGHT_CAMP && ClientKeyPressed(KEY_ENTER)) ||
            AdventureHit(NightChoiceBounds(choice));
        if (!picked || !NightChoiceEnabled(sim, choice)) continue;
        if (ApplyCommand(journal, sim, NightChoiceCommand(choice),
                         message, message_capacity)) {
            local->carriage_stopped = false;
            (void)snprintf(message, message_capacity, "%s",
                choice == NIGHT_LODGE ? "Warm beds. The road looks safer." :
                choice == NIGHT_DRIVE ? "The lanterns are lit. You drive on." :
                choice == NIGHT_SUPPER ? "Hot bread, then sleep. Morning comes." :
                                         "A cold camp. Morning comes.");
        }
        break;
    }
    return true;
}

static void DrawNightStop(const CcSim *sim)
{
    Rectangle panel = NightStopPanel();
    int x = (int)panel.x + 24;
    bool house = CcSimJourneyRoadHouseAvailable(sim);
    char labels[NIGHT_CHOICES][96];
    const char *notes[NIGHT_CHOICES] = {
        "The team rests.",
        CcSimCampSupperAvailable(sim) ? "The team rests half as well again." :
                                        "You have no bread to spare.",
        !house ? "No road house is near this stop." :
        NightChoiceEnabled(sim, NIGHT_LODGE) ?
            "Best rest, small repairs, and no riders on your trail." :
            "You cannot afford the beds.",
        "Saves 8 hours. Tires the team and wears the wheels."
    };
    (void)snprintf(labels[NIGHT_CAMP], sizeof(labels[0]), "1  Make camp");
    (void)snprintf(labels[NIGHT_SUPPER], sizeof(labels[0]),
                   "2  Camp with supper: 1 bread");
    if (house)
        (void)snprintf(labels[NIGHT_LODGE], sizeof(labels[0]),
            "3  %.40s: %" PRId64 " crowns",
            CcSimRoadHouseName(sim, sim->journey.route_id),
            CcSimRoadHouseCost(sim, sim->journey.route_id));
    else (void)snprintf(labels[NIGHT_LODGE], sizeof(labels[0]),
                        "3  Road house");
    (void)snprintf(labels[NIGHT_DRIVE], sizeof(labels[0]),
                   "4  Drive through the night");
    ClientTouchHeading("Night falls", TextFormat(
        "Team %d%%. Wagon %d%%. Purse %" PRId64 " crowns.",
        CcSimHorseTeamReadiness(sim), sim->carriage.condition,
        sim->player.coins));
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  Fade(BACKGROUND, 0.45f));
    DrawPanel(panel, Fade(PANEL_DEEP, 0.97f));
    CcOverlayDrawText("Night falls", x, (int)panel.y + 16,
                      AdventureTextSize(22), CC_GOLD);
    CcOverlayDrawText(TextFormat("Team %d%%  Wagon %d%%  %" PRId64 " crowns",
        CcSimHorseTeamReadiness(sim), sim->carriage.condition,
        sim->player.coins), x, (int)panel.y + 43, 12, MUTED);
    AdventureButton(NightMenuBounds(), "Menu  Esc", true, false);
    for (int32_t choice = 0; choice < NIGHT_CHOICES; ++choice) {
        Rectangle bounds = NightChoiceBounds(choice);
        AdventureButton(bounds, labels[choice],
                        NightChoiceEnabled(sim, choice), false);
        int size = 13;
        while (size > 10 && CcOverlayMeasureText(notes[choice], size) >
                                (int)bounds.width - 12) --size;
        CcOverlayDrawText(notes[choice], x + 12, (int)bounds.y + 50, size,
                          MUTED);
    }
}

/* Drives a real second trip to its night stop, for the test and the capture.
   Only a campaign's opening trip is too short to have one. */
static bool StageNightStop(CcSim *sim, char *error, size_t error_capacity)
{
    CcSimInit(sim, UINT32_C(0x5ca17));
    CcRoute *route = &sim->routes[0];
    route->closed = false;
    sim->player.location_id = route->from_id;
    sim->carriage.location_id = route->from_id;
    for (int32_t trip = 0; trip < 2; ++trip) {
        CcCommand travel = {.kind = CC_COMMAND_TRAVEL,
            .target_id = trip == 0 ? route->to_id : route->from_id};
        if (!CcSimApply(sim, &travel, error, error_capacity)) return false;
        sim->journey.ambush_pending = false;
        for (int32_t step = 0; step < 20000 && sim->journey.active; ++step) {
            CcJourneyStopKind stop = CcSimJourneyStop(sim);
            if (stop == CC_JOURNEY_STOP_OVERNIGHT) return true;
            sim->pony_company.encounter = -1;
            const CcRoadSite *site = CcSimJourneyRoadSiteStop(sim);
            if (site != NULL) {
                CcCommand pass = {.kind = CC_COMMAND_PASS_ROAD_SITE,
                                  .target_id = site->id};
                if (!CcSimApply(sim, &pass, error, error_capacity)) return false;
            } else if (stop == CC_JOURNEY_STOP_MIDDAY) {
                CcCommand rest = {.kind = CC_COMMAND_TAKE_JOURNEY_BREAK};
                if (!CcSimApply(sim, &rest, error, error_capacity)) return false;
            } else if (sim->journey.phase == CC_JOURNEY_PHASE_ROAD_CHOICE) {
                CcRoadLegPreview legs[3];
                int32_t count = CcRoadNextLegPreviews(sim, legs, 3), leg = 0;
                while (leg < count &&
                       (legs[leg].direction != sim->journey.road_direction ||
                        legs[leg].segment_id == CC_PILOT_ROAD_MILL_SEGMENT_ID))
                    ++leg;
                if (leg == count) return false;
                CcCommand choose = {.kind = CC_COMMAND_CHOOSE_ROAD_LEG,
                                    .target_id = legs[leg].decision_token};
                if (!CcSimApply(sim, &choose, error, error_capacity)) return false;
            } else CcSimAdvanceRuntimeTicks(sim, CC_WORLD_TICKS_PER_SECOND);
        }
        if (sim->journey.active) return false;
    }
    return false;
}
