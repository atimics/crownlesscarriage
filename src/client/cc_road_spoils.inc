/* The pause after a won road fight: what it cost and what it paid. The
   numbers are read from the world before and after the fight is resolved, so
   the panel can only show what really changed. */

/* The company's newest road trophy. Slots are reused, so age is in the id. */
static const CcTreasure *PlayerTrophy(const CcSim *sim)
{
    const CcTreasure *newest = NULL;
    for (int32_t i = 0; i < sim->treasure_count; ++i) {
        const CcTreasure *treasure = &sim->treasures[i];
        if (treasure->destroyed || treasure->owner_id != sim->player.id ||
            strncmp(treasure->name, "Outlaw Trophy", 13) != 0) continue;
        if (newest == NULL || treasure->id > newest->id) newest = treasure;
    }
    return newest;
}

/* Resolves the won fight and puts the company back on the road. */
static bool ResolveRoadVictory(CcJournal *journal, CcSim *sim,
                               LocalState *local, char *message,
                               size_t message_capacity)
{
    int32_t health_lost = (int32_t)ceilf(
        CC_LOCAL_COMBAT_MAX_HEALTH - local->agent.combat.health);
    health_lost = health_lost < 0 ? 0 : health_lost > 100 ? 100 : health_lost;
    RoadSpoils spoils = {.open = !CcCoopClientActive(),
                         .health_lost = health_lost,
                         .good = CC_GOOD_FOOD};
    CcPlayerCompany before = sim->player;
    int32_t condition = sim->carriage.condition;
    CcCommand victory = {.kind = CC_COMMAND_RESOLVE_ENCOUNTER_COMBAT,
                         .amount = health_lost + 1};
    if (!ApplyCommand(journal, sim, victory, message, message_capacity))
        return false;
    spoils.carriage_damage = condition - sim->carriage.condition;
    spoils.wound_cost = before.coins - sim->player.coins;
    for (int32_t good = 0; good < CC_GOOD_COUNT; ++good) {
        int32_t gained = sim->player.cargo[good] - before.cargo[good];
        if (gained <= 0) continue;
        spoils.good = (CcGood)good;
        spoils.quantity = gained;
    }
    const CcTreasure *trophy = PlayerTrophy(sim);
    if (trophy != NULL && sim->player.treasure_cargo_slots >
                              before.treasure_cargo_slots) {
        (void)snprintf(spoils.trophy, sizeof(spoils.trophy), "%s",
                       trophy->name);
        spoils.trophy_value = trophy->appraised_value;
    }
    BeginRoadTravelState(sim, local);
    local->road_spoils = spoils;
    return true;
}

static Rectangle RoadSpoilsPanel(void)
{
    float width = fminf(560.0f, (float)GetScreenWidth() - 40.0f);
    float height = 316.0f;
    return (Rectangle){((float)GetScreenWidth() - width) * 0.5f,
        fmaxf(20.0f, ((float)GetScreenHeight() - height) * 0.5f),
        width, height};
}

static Rectangle RoadSpoilsButton(void)
{
    Rectangle panel = RoadSpoilsPanel();
    return (Rectangle){panel.x + 28.0f, panel.y + panel.height - 66.0f,
                       panel.width - 56.0f, 44.0f};
}

/* Holds the road until the player drives on. */
static bool HandleRoadSpoilsInput(LocalState *local, ClientView view)
{
    if (!local->road_spoils.open) return false;
    if (view != VIEW_LOCAL || !local->journey_travel_active) {
        local->road_spoils.open = false;
        return false;
    }
    if (ClientKeyPressed(KEY_ENTER) || ClientKeyPressed(KEY_ONE) ||
        ClientKeyPressed(KEY_ESCAPE) || AdventureHit(RoadSpoilsButton()))
        local->road_spoils.open = false;
    return true;
}

static void DrawRoadSpoils(const LocalState *local)
{
    const RoadSpoils *spoils = &local->road_spoils;
    if (!spoils->open) return;
    Rectangle panel = RoadSpoilsPanel();
    int x = (int)panel.x + 28;
    int right = (int)(panel.x + panel.width) - 28;
    const char *title = spoils->health_lost == 0 ? "Not a scratch" :
        spoils->health_lost < 50 ? "The road is yours" : "You held, barely";
    char goods[96];
    if (spoils->quantity > 0)
        (void)snprintf(goods, sizeof(goods), "%d %s", spoils->quantity,
                       CcGoodName(spoils->good));
    else (void)snprintf(goods, sizeof(goods), "Nothing worth taking");
    char trophy[96] = "";
    if (spoils->trophy[0] != '\0')
        (void)snprintf(trophy, sizeof(trophy), "%s, worth %d", spoils->trophy,
                       spoils->trophy_value);
    ClientTouchHeading(title, TextFormat(
        "Health lost %d. Carriage damage %d. Healer %" PRId64
        " crowns. Taken: %s. %s", spoils->health_lost,
        spoils->carriage_damage, spoils->wound_cost, goods, trophy));
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  Fade(BACKGROUND, 0.45f));
    DrawPanel(panel, Fade(PANEL_DEEP, 0.97f));
    CcOverlayDrawText(title, x, (int)panel.y + 24, AdventureTextSize(24),
                      CC_GOLD);
    struct { const char *label; char value[32]; bool bad; } rows[3];
    rows[0].label = "Health lost";
    (void)snprintf(rows[0].value, sizeof(rows[0].value), "%d",
                   spoils->health_lost);
    rows[0].bad = spoils->health_lost > 0;
    rows[1].label = "Carriage damage";
    (void)snprintf(rows[1].value, sizeof(rows[1].value), "%d",
                   spoils->carriage_damage);
    rows[1].bad = spoils->carriage_damage > 0;
    rows[2].label = "Healer";
    (void)snprintf(rows[2].value, sizeof(rows[2].value), "%" PRId64 " crowns",
                   spoils->wound_cost);
    rows[2].bad = spoils->wound_cost > 0;
    int size = AdventureTextSize(16);
    int y = (int)panel.y + 70;
    for (int32_t i = 0; i < 3; ++i, y += 27) {
        CcOverlayDrawText(rows[i].label, x, y, size, MUTED);
        CcOverlayDrawText(rows[i].value,
            right - CcOverlayMeasureText(rows[i].value, size), y, size,
            rows[i].bad ? DANGER : TEAL);
    }
    DrawLine(x, y + 2, right, y + 2, Fade(TEAL, 0.5f));
    y += 16;
    CcOverlayDrawText("Spoils", x, y, size, MUTED);
    CcOverlayDrawText(goods, right - CcOverlayMeasureText(goods, size), y,
                      size, spoils->quantity > 0 ? INK : MUTED);
    if (trophy[0] != '\0') {
        int fitted = size;
        while (fitted > 10 &&
               CcOverlayMeasureText(trophy, fitted) > right - x) --fitted;
        CcOverlayDrawText(trophy, right - CcOverlayMeasureText(trophy, fitted),
                          y + 27, fitted, CC_GOLD);
    }
    AdventureButton(RoadSpoilsButton(), "Drive on  Enter", true, false);
}
