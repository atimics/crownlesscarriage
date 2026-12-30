/* A won fight reports the health it cost, shows the true result, holds the
   road until the player drives on. */
static int CheckRoadSpoils(const CcSim *blocked)
{
    static CcSim sim;
    static LocalState local;
    char message[256] = "", feedback[256] = "";
    ClientView view = VIEW_LOCAL, return_view = VIEW_LOCAL;
    int32_t selected = 0, selected_situation = 0;
    float feedback_age = 0;
    const char *path = "road-spoils.ccsave";
    char error[192] = "";
    sim = *blocked;
    (void)remove(path);
    CcJournal *journal = CcJournalStart(path, &sim, error, sizeof(error));
    if (journal == NULL) return ClientRegressionFailure(error);
    ResetLocalState(&local);
    BeginRoadLocalState(&sim, &local, true);
    local.agent.combat.health = 60.0f;
    CcMoney coins = sim.player.coins;
    int32_t condition = sim.carriage.condition;
    CcRoadCombatCost cost = CcSimRoadCombatCost(&sim, 40);
    if (!ResolveRoadVictory(journal, &sim, &local, message, sizeof(message)) ||
        !local.road_spoils.open || local.road_spoils.health_lost != 40 ||
        local.road_spoils.carriage_damage != cost.carriage ||
        local.road_spoils.wound_cost != cost.crowns ||
        sim.player.coins != coins - cost.crowns ||
        sim.carriage.condition != condition - cost.carriage)
        return ClientRegressionFailure("The spoils panel must show the real cost of the fight.");
    int32_t elapsed = sim.journey.elapsed_subticks;
    uint64_t held = CcSimHash(&sim);
    for (int32_t frame = 0; frame < 120; ++frame)
        HandleInput(&journal, &sim, &selected, &selected_situation,
            &view, &return_view, &local, (RenderTexture2D){0},
            (Rectangle){0}, 1.0f / 60.0f, path, "", message,
            sizeof(message), feedback, sizeof(feedback), &feedback_age);
    if (!local.road_spoils.open || CcSimHash(&sim) != held ||
        BuildContextActions(&sim, &local, view, 0, 0).count != 0)
        return ClientRegressionFailure("The road must wait while the spoils panel is open.");
    queued_key_press[KEY_ENTER] = true;
    HandleInput(&journal, &sim, &selected, &selected_situation,
        &view, &return_view, &local, (RenderTexture2D){0},
        (Rectangle){0}, 1.0f / 60.0f, path, "", message,
        sizeof(message), feedback, sizeof(feedback), &feedback_age);
    ClientInputClearPressed();
    if (local.road_spoils.open || !local.journey_travel_active ||
        sim.journey.elapsed_subticks != elapsed)
        return ClientRegressionFailure("Enter must close the spoils panel and keep the road.");
    /* The report is in the save, so a reload repeats the same result. */
    held = CcSimHash(&sim);
    if (!CcJournalClose(&journal, &sim, error, sizeof(error)))
        return ClientRegressionFailure(error);
    journal = CcJournalResume(path, &sim, error, sizeof(error));
    if (journal == NULL || CcSimHash(&sim) != held)
        return ClientRegressionFailure("A saved road victory must reload unchanged.");
    if (!CcJournalClose(&journal, &sim, error, sizeof(error)))
        return ClientRegressionFailure(error);
    (void)remove(path);
    return 0;
}

/* The road stops for the night and waits for one of four real choices. */
static int CheckNightStop(void)
{
    static CcSim staged, sim;
    static LocalState local;
    char error[192] = "";
    if (!StageNightStop(&staged, error, sizeof(error)))
        return ClientRegressionFailure("A second trip must reach a night stop.");
    staged.player.coins = 500;
    staged.player.cargo[CC_GOOD_BREAD] = 1;
    for (int32_t choice = 0; choice < NIGHT_CHOICES; ++choice) {
        char message[256] = "", feedback[256] = "";
        ClientView view = VIEW_LOCAL, return_view = VIEW_LOCAL;
        int32_t selected = 0, selected_situation = 0;
        float feedback_age = 0;
        const char *path = "night-stop.ccsave";
        sim = staged;
        (void)remove(path);
        CcJournal *journal = CcJournalStart(path, &sim, error, sizeof(error));
        if (journal == NULL) return ClientRegressionFailure(error);
        ResetLocalState(&local);
        BeginRoadTravelState(&sim, &local);
        local.travel_fast_forward = true;
        uint64_t held = CcSimHash(&sim);
        if (!AdvanceStorybookTravel(journal, &sim, &local, 120, error,
                                    sizeof(error)) ||
            CcSimHash(&sim) != held)
            return ClientRegressionFailure("The road must wait for the night choice.");
        for (int32_t frame = 0; frame < 120; ++frame)
            HandleInput(&journal, &sim, &selected, &selected_situation,
                &view, &return_view, &local, (RenderTexture2D){0},
                (Rectangle){0}, 1.0f / 60.0f, path, "", message,
                sizeof(message), feedback, sizeof(feedback), &feedback_age);
        if (CcSimHash(&sim) != held || local.travel_fast_forward ||
            BuildContextActions(&sim, &local, view, 0, 0).count != 0)
            return ClientRegressionFailure("The night panel must hold the input.");
        bool enabled = NightChoiceEnabled(&sim, choice);
        if (!enabled && choice != NIGHT_LODGE)
            return ClientRegressionFailure("The night choice must be open.");
        queued_key_press[KEY_ONE + choice] = true;
        HandleInput(&journal, &sim, &selected, &selected_situation,
            &view, &return_view, &local, (RenderTexture2D){0},
            (Rectangle){0}, 1.0f / 60.0f, path, "", message,
            sizeof(message), feedback, sizeof(feedback), &feedback_age);
        ClientInputClearPressed();
        bool slept = sim.current_day != staged.current_day ||
            sim.clock.minute_subticks != staged.clock.minute_subticks;
        if (NightStopOpen(&sim, view) == enabled ||
            (enabled && slept != (choice != NIGHT_DRIVE)) ||
            (sim.player.cargo[CC_GOOD_BREAD] == 0) != (choice == NIGHT_SUPPER) ||
            (sim.player.coins < staged.player.coins) !=
                (enabled && choice == NIGHT_LODGE))
            return ClientRegressionFailure("Each night choice must have its own cost.");
        held = CcSimHash(&sim);
        if (!CcJournalClose(&journal, &sim, error, sizeof(error)))
            return ClientRegressionFailure(error);
        journal = CcJournalResume(path, &sim, error, sizeof(error));
        if (journal == NULL || CcSimHash(&sim) != held)
            return ClientRegressionFailure("A saved night must reload unchanged.");
        if (!CcJournalClose(&journal, &sim, error, sizeof(error)))
            return ClientRegressionFailure(error);
        (void)remove(path);
    }
    return 0;
}

static int RunRoadBlockChoiceRegression(void)
{
    CcSim sim;
    CcSimInit(&sim, UINT32_C(0x5ca17));
    CcRoute *route = &sim.routes[0];
    route->closed = false;
    sim.player.location_id = route->from_id;
    sim.carriage.location_id = route->from_id;
    sim.bandits[0].route_id = route->id;
    CcCommand travel = {
        .kind = CC_COMMAND_TRAVEL,
        .target_id = route->to_id
    };
    char error[192] = "", message[256] = "", feedback[256] = "";
    if (!CcSimApply(&sim, &travel, error, sizeof(error)))
        return ClientRegressionFailure(error);
    sim.journey.ambush_pending = true;
    sim.journey.ambush_warned = false;
    sim.journey.ambush_resolved = false;
    sim.journey.encounter_triggered = false;
    for (int32_t step = 0; step < 6000 &&
         !sim.journey.ambush_warned; ++step) {
        if (sim.journey.phase == CC_JOURNEY_PHASE_ROAD_CHOICE) {
            CcRoadLegPreview previews[3];
            int32_t count = CcRoadNextLegPreviews(&sim, previews, 3);
            bool selected = false;
            for (int32_t i = 0; i < count; ++i) {
                if (previews[i].direction != sim.journey.road_direction ||
                    previews[i].segment_id == CC_PILOT_ROAD_MILL_SEGMENT_ID)
                    continue;
                CcCommand leg = {
                    .kind = CC_COMMAND_CHOOSE_ROAD_LEG,
                    .target_id = previews[i].decision_token
                };
                if (!CcSimApply(&sim, &leg, error, sizeof(error)))
                    return ClientRegressionFailure(error);
                selected = true;
                break;
            }
            if (!selected) return ClientRegressionFailure("A road leg is missing.");
        } else CcSimAdvanceRuntimeTicks(&sim, CC_WORLD_TICKS_PER_SECOND);
    }
    if (!sim.journey.ambush_warned)
        return ClientRegressionFailure("The scout warning is missing.");
    const char *warning = TravelForecastLine(&sim);
    if (strstr(warning, sim.bandits[0].name) == NULL ||
        strstr(warning, "CAREFUL PACE") == NULL)
        return ClientRegressionFailure("The road warning needs its saved claimant and bypass.");
    for (int32_t step = 0; step < 6000 &&
         sim.journey.phase != CC_JOURNEY_PHASE_BLOCKED; ++step) {
        if (sim.journey.phase == CC_JOURNEY_PHASE_ROAD_CHOICE) {
            CcRoadLegPreview previews[3];
            int32_t count = CcRoadNextLegPreviews(&sim, previews, 3);
            bool selected = false;
            for (int32_t i = 0; i < count; ++i) {
                if (previews[i].direction != sim.journey.road_direction ||
                    previews[i].segment_id == CC_PILOT_ROAD_MILL_SEGMENT_ID)
                    continue;
                CcCommand leg = {
                    .kind = CC_COMMAND_CHOOSE_ROAD_LEG,
                    .target_id = previews[i].decision_token
                };
                if (!CcSimApply(&sim, &leg, error, sizeof(error)))
                    return ClientRegressionFailure(error);
                selected = true;
                break;
            }
            if (!selected) return ClientRegressionFailure("A road leg is missing.");
        } else if (sim.journey.phase == CC_JOURNEY_PHASE_RESTING) {
            CcCommand rest = {
                .kind = CcSimJourneyStop(&sim) == CC_JOURNEY_STOP_MIDDAY ?
                    CC_COMMAND_TAKE_JOURNEY_BREAK : CC_COMMAND_MAKE_CAMP
            };
            if (!CcSimApply(&sim, &rest, error, sizeof(error)))
                return ClientRegressionFailure(error);
        } else CcSimAdvanceRuntimeTicks(&sim, CC_WORLD_TICKS_PER_SECOND);
    }
    if (sim.journey.phase != CC_JOURNEY_PHASE_BLOCKED)
        return ClientRegressionFailure("The warned riders never reached the road block.");
    LocalState local = {0};
    ResetLocalState(&local);
    ContextActionSet cards = BuildContextActions(
        &sim, &local, VIEW_ENCOUNTER, 0, 0);
    int32_t withdraw_index = WorldCardIndex(
        &cards, CONTEXT_ACTION_WITHDRAW, 0);
    const CcSettlement *origin = CcSimSettlement(
        &sim, sim.journey.origin_id);
    int32_t return_minutes = CcSimJourneyWithdrawalMinutes(&sim);
    char return_time[32];
    (void)snprintf(return_time, sizeof(return_time), "RETURN %dH %02dM",
                   return_minutes / 60, return_minutes % 60);
    if (withdraw_index < 0 || origin == NULL ||
        strstr(cards.items[withdraw_index].label, origin->name) == NULL ||
        strstr(cards.items[withdraw_index].label, "0 crowns") == NULL ||
        strstr(cards.items[withdraw_index].detail, return_time) == NULL)
        return ClientRegressionFailure("The road choice needs exact retreat terms.");
    if (CheckRoadSpoils(&sim) != 0 || CheckNightStop() != 0) return 1;
    CcMoney coins = sim.player.coins;
    int32_t cargo = CcPlayerCargoUsed(&sim.player);
    int32_t day = sim.current_day;
    int32_t minute = sim.clock.minute_subticks;
    const char *path = "road-block-choice.ccsave";
    (void)remove(path);
    CcJournal *journal = CcJournalStart(
        path, &sim, error, sizeof(error));
    if (journal == NULL) return ClientRegressionFailure(error);
    ClientView view = VIEW_ENCOUNTER, return_view = VIEW_LOCAL;
    int32_t selected = 0, selected_situation = 0;
    float feedback_age = 0;
    queued_key_press[KEY_THREE] = true;
    HandleInput(&journal, &sim, &selected, &selected_situation,
        &view, &return_view, &local, (RenderTexture2D){0},
        (Rectangle){0}, 1.0f / 60.0f, path, "", message,
        sizeof(message), feedback, sizeof(feedback), &feedback_age);
    ClientInputClearPressed();
    int32_t elapsed_return =
        (sim.current_day - day) * CC_WORLD_DAY_SUBTICKS +
        sim.clock.minute_subticks - minute;
    if (view != VIEW_LOCAL || sim.journey.active ||
        sim.carriage.location_id != origin->id ||
        sim.player.coins != coins || CcPlayerCargoUsed(&sim.player) != cargo ||
        elapsed_return != return_minutes * CC_WORLD_MINUTE_SUBTICKS ||
        CcSimRecentEvent(&sim, 0)->kind != CC_EVENT_ENCOUNTER_WITHDRAWN) {
        (void)fprintf(stderr, "Road choice: view=%d active=%d carriage=%llu origin=%llu coins=%lld cargo=%d day=%d minute=%d event=%d message=%s\n",
            (int)view, (int)sim.journey.active,
            (unsigned long long)sim.carriage.location_id,
            (unsigned long long)origin->id, (long long)sim.player.coins,
            CcPlayerCargoUsed(&sim.player), sim.current_day,
            sim.clock.minute_subticks, (int)CcSimRecentEvent(&sim, 0)->kind,
            message);
        (void)CcJournalClose(&journal, &sim, error, sizeof(error));
        (void)remove(path);
        return ClientRegressionFailure("The third encounter choice must save the quoted withdrawal.");
    }
    if (!CcJournalClose(&journal, &sim, error, sizeof(error)))
        return ClientRegressionFailure(error);
    (void)remove(path);
    (void)puts("Road block choice: named warning, exact retreat card and native input passed");
    return 0;
}
