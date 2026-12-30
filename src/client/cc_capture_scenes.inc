/* Scene fixtures run at the same startup boundaries as normal play. */
typedef struct CcCaptureScene {
    CcSim *sim;
    LocalState *local;
    CcCaptureState *state;
    int32_t *selected;
    int32_t *selected_situation;
    ClientView *view;
    ClientView *return_view;
    CcClientPreferences *preferences;
    int argc;
    char **argv;
} CcCaptureScene;

#if defined(CC_CLIENT_SELF_TESTS)
static void PrepareActionReel(LocalState *local, ActionReelState *reel)
{
    *reel = (ActionReelState){0};
    local->market_interior = false;
    CcLocalAgentInit(&local->agent, (Vector2){1.82f, 7.50f}, false);
    CcLocalCombatSetTeam(&local->agent, CC_COMBAT_PLAYER);
    for (int32_t discipline = 0;
         discipline < CC_ATHLETIC_DISCIPLINE_COUNT; ++discipline) {
        CcLocalAgentSetAthleticLevel(
            &local->agent, (CcAthleticDiscipline)discipline,
            CC_ATHLETIC_MAX_LEVEL);
    }
    local->agent.facing_yaw = 0.5f * PI;
    (void)CcLocalAgentSetExactTarget(
        &local->agent, (Vector3){3.50f, 0.0f, 7.50f}, false);

    local->course.alarm_active = true;
    local->course.alarm_countdown = 1000.0f;
    local->course.combat_origin = (Vector3){15.40f, 0.0f, 9.65f};
    for (int32_t i = 0; i < CC_LOCAL_COURSE_RUNNER_COUNT; ++i) {
        CcLocalAgentInit(&local->course.runners[i].agent,
                         (Vector2){88.0f + (float)i, 66.0f}, false);
        local->course.runners[i].agent.crowned = false;
        CcLocalCombatSetTeam(&local->course.runners[i].agent,
                             CC_COMBAT_GUARD);
    }
    CcLocalAgent *opponent = &local->course.raiders[0];
    /* A town fence crosses the old walk in from the east. */
    CcLocalAgentInit(opponent, (Vector2){15.40f, 9.65f}, false);
    opponent->crowned = false;
    opponent->tunic_color = DANGER;
    opponent->facing_yaw = -0.5f * PI;
    CcLocalCombatSetTeam(opponent, CC_COMBAT_RAIDER);
    CcLocalAgentSetAthleticLevel(opponent, CC_ATHLETIC_MOBILITY, 3);
    CcLocalAgentSetAthleticLevel(opponent, CC_ATHLETIC_POWER, 3);
    CcLocalAgentInit(&local->course.raiders[1],
                     (Vector2){91.0f, 65.0f}, false);
    local->course.raiders[1].crowned = false;
    CcLocalCombatSetTeam(&local->course.raiders[1], CC_COMBAT_RAIDER);
}

static void PrepareGameplayReel(CcSim *sim, LocalState *local,
                                GameplayReelState *reel,
                                int32_t *selected,
                                int32_t *selected_situation,
                                ClientView *view, ClientView *return_view)
{
    *reel = (GameplayReelState){0};
    if (sim->player.coins < 120) sim->player.coins = 120;
    *selected = FirstOutgoingRouteIndex(sim);
    *selected_situation = FirstDeliverySituationIndex(sim);
    *view = VIEW_LOCAL;
    *return_view = VIEW_LOCAL;
    ResetLocalState(local);
    RepositionHero(local, (Vector2){44.25f, 28.85f}, false);
    local->course.alarm_countdown = 1000.0f;
    (void)CcLocalAgentSetExactTarget(
        &local->agent, (Vector3){41.90f, 0.0f, 28.45f}, false);
}

static bool CheckPonyInterface(CcSim *sim, LocalState *local, int32_t pony)
{
    char message[256] = {0};
    ClientInputClearPressed();
    queued_key_press[KEY_ENTER] = true;
    if (!HandlePonyInput(NULL, sim, local, VIEW_LOCAL, (ContextAction){0}, message, sizeof(message)) ||
        !sim->pony_company.ponies[pony].ready) return false;
    CcPonyCompany ready = sim->pony_company;
    CcHorse horses[2] = {sim->horse_team[0], sim->horse_team[1]};
    for (int32_t slot = 0; slot < CcSimHorseTeamCount(sim); ++slot) {
        ClientInputClearPressed();
        queued_key_press[KEY_ONE + slot] = true;
        if (!HandlePonyInput(NULL, sim, local, VIEW_LOCAL, (ContextAction){0}, message, sizeof(message)) ||
            sim->pony_company.team[slot] != pony ||
            sim->pony_company.team[1 - slot] != ready.team[1 - slot] ||
            sim->pony_company.ponies[ready.team[slot]].route_id == 0U ||
            sim->pony_company.ponies[ready.team[slot]].releases !=
                ready.ponies[ready.team[slot]].releases + 1) return false;
        sim->pony_company = ready;
        sim->horse_team[0] = horses[0];
        sim->horse_team[1] = horses[1];
    }
    ClientInputClearPressed();
    queued_key_press[KEY_F7] = true;
    if (!HandleCarriageTabs(local, VIEW_CARRIAGE) ||
        local->carriage_tab != CARRIAGE_PONIES) return false;
    ClientInputClearPressed();
    queued_key_press[KEY_ONE] = true;
    if (!HandleCarriageTabs(local, VIEW_CARRIAGE) ||
        local->carriage_tab != CARRIAGE_OVERVIEW) return false;
    ClientInputClearPressed();
    (void)puts("PASS pony interface: quest, harnessed swap slots, carriage tabs");
    return true;
}

static void CcCaptureSceneAbort(RenderTexture2D target, ClientMapTextures *maps,
                                 CcClientInstanceLock *lock)
{
    CcLocalRendererShutdown();
    UnloadRenderTexture(target);
    ReleaseMapTextures(maps);
    CcCoopClientShutdown();
    CcOverlayUnloadBodyFont();
    CloseWindow();
    CcClientInstanceLockRelease(lock);
}

static void CcCapturePrepareJourney(const CcCaptureRequest *request, CcSim *sim)
{
    if (request->capture_mine_road || request->capture_mine_road_reverse) {
        const CcRoadSite *site=CcMineSite(sim);
        const CcRoute *route=site!=NULL?CcSimRoute(sim,site->route_id):NULL;
        if(route==NULL) return;
        CcId origin=request->capture_mine_road_reverse?route->to_id:route->from_id;
        CcId destination=request->capture_mine_road_reverse?route->from_id:route->to_id;
        sim->player.location_id=origin;
        sim->carriage.location_id=origin;
        char error[192];
        CcCommand travel={.kind=CC_COMMAND_TRAVEL,.target_id=destination};
        if(!CcSimApply(sim,&travel,error,sizeof(error))) return;
        sim->journey.situation_id=0U;
        sim->journey.encounter_subticks=0;
        sim->journey.ambush_pending=false;
        sim->journey.encounter_triggered=true;
        sim->pony_company.encounter=-1;
        sim->player.reputation=1;
        int32_t branch=CcMineBranchSubtick(sim);
        if(branch>=0) {
            sim->journey.elapsed_subticks=branch;
            sim->carriage.progress_milli=(int32_t)(
                (int64_t)branch*1000/sim->journey.total_subticks);
        }
        return;
    }
    if (!(request->capture_encounter || request->capture_travel ||
          request->capture_route_sight || request->capture_road ||
          request->capture_parley || request->capture_aftermath ||
          request->capture_creature_horse || request->capture_road_arrival)) return;
    PrepareReviewJourney(sim, (CcReviewJourneyOptions){
        .clear_route_knowledge = request->capture_route_sight,
        .suppress_encounter = request->capture_road_arrival ||
            request->capture_route_sight || request->capture_storybook,
        .advance_trip = request->capture_travel || request->capture_route_sight ||
            request->capture_creature_horse || request->capture_road_arrival,
        .finish_arrival = request->capture_road_arrival,
        .resolve_combat = request->capture_aftermath,
        .target_progress = request->capture_road_arrival ? 850 :
            request->capture_storybook ? (int32_t)(request->storybook_progress * 1000.0f + 0.5f) :
            request->capture_route_sight ? (int32_t)(request->capture_route_sight_progress * 1000.0f + 0.5f) : 200,
        .tick_step = request->capture_storybook ? 1 : CC_WORLD_TICKS_PER_SECOND,
    });
}

/* The Return's review trip, shared by --capture-return and
   --capture-gate-voice so both frames show the same world: ride the region
   by the real roads, wait out the days away, and ride back -- the same
   shape of trip as tools/return_digest.c's RideAll, using its ride driver
   (sim/cc_return_ride.h). Only Thornford and Silverwick are ever the ride's
   two ends; TOWN is always the return leg's destination, so an intermediate
   town (Gloamgate) is read the moment the company arrives there, before a
   further departure would stamp a new "last seen" over the one we want to
   compare against. */
static bool CaptureReturnTrip(CcSim *sim, CcId town, int32_t days)
{
    CcId thornford = CcReturnRideTownByName(sim, "Thornford");
    CcId silverwick = CcReturnRideTownByName(sim, "Silverwick");
    if (town == 0U || thornford == 0U || silverwick == 0U) {
        (void)fprintf(stderr, "capture return: unknown town\n");
        return false;
    }
    CcId home = town == silverwick ? silverwick : thornford;
    CcId far = home == thornford ? silverwick : thornford;
    if (sim->player.location_id != home) {
        sim->player.location_id = home;
        sim->carriage.location_id = home;
    }
    char ride_error[256];
    if (!CcReturnRideAlongPath(sim, far, ride_error, sizeof(ride_error))) {
        (void)fprintf(stderr, "capture return: %s\n", ride_error);
        return false;
    }
    CcSimAdvanceDays(sim, days);
    if (!CcReturnRideAlongPath(sim, town, ride_error, sizeof(ride_error))) {
        (void)fprintf(stderr, "capture return: %s\n", ride_error);
        return false;
    }
    return true;
}

/* Stop the ride back when the company meets news of the wanted channel. */
static bool CaptureRoadNewsMet(const CcSim *sim, void *context)
{
    const int32_t *channel = context;
    const CcRoadNews *news = CcRoadNewsLatest(sim, NULL);
    return news != NULL && news->channel == *channel;
}

/* The Return, milestone 4: the review trip of --capture-return, stopped on
   the road back at the first news of the wanted channel. */
static bool CaptureRoadNewsTrip(CcSim *sim, int32_t days, int32_t channel)
{
    CcId thornford = CcReturnRideTownByName(sim, "Thornford");
    CcId silverwick = CcReturnRideTownByName(sim, "Silverwick");
    if (thornford == 0U || silverwick == 0U) return false;
    if (sim->player.location_id != thornford) {
        sim->player.location_id = thornford;
        sim->carriage.location_id = thornford;
    }
    char ride_error[256];
    if (!CcReturnRideAlongPath(sim, silverwick, ride_error, sizeof(ride_error))) {
        (void)fprintf(stderr, "capture road news: %s\n", ride_error);
        return false;
    }
    CcSimAdvanceDays(sim, days);
    if (!CcReturnRideUntil(sim, thornford, CaptureRoadNewsMet, &channel,
                           ride_error, sizeof(ride_error))) {
        (void)fprintf(stderr, "capture road news: %s\n", ride_error);
        return false;
    }
    sim->journey.ambush_pending = false;
    sim->pony_company.encounter = -1;
    CcId town = 0U;
    const CcRoadNews *news = CcRoadNewsLatest(sim, &town);
    (void)printf("road news: day %d, %s about %s on the road to %s\n",
                 news->day, CcRoadNewsChannelName((CcRoadNewsChannel)news->channel),
                 CcSimSettlement(sim, town)->name,
                 CcSimSettlement(sim, sim->journey.destination_id)->name);
    return true;
}

static bool CcCapturePrepareWorld(const CcCaptureRequest *request, CcSim *sim, char **argv)
{
    if (request->capture_road_news)
        return CaptureRoadNewsTrip(sim, request->capture_road_news_days,
                                   request->capture_road_news_channel);
    if (request->capture_gate_voice) {
        /* The same trip as --capture-return; TOWN is a settlement index. */
        if (request->capture_town_index >= sim->settlement_count ||
            !CaptureReturnTrip(sim,
                sim->settlements[request->capture_town_index].id,
                request->capture_gate_days)) {
            (void)fprintf(stderr, "The gate-voice ride did not reach the town.\n");
            return false;
        }
        return true;
    }
    if (request->capture_ux && request->capture_ux_view >= 21 && request->capture_ux_view <= 24) {
        char path[1024], error[256];
        if (!ResolveClientAssetPath(CC_DEEP_WYRM_ASSET, path, sizeof(path))) return false;
        if (!CcStartingCampaignDeepWyrm(sim, path, error, sizeof(error))) {
            (void)fprintf(stderr, "%s\n", error);
            return false;
        }
        return true;
    }
    if (request->capture_return) {
        CcId town = CcReturnRideTownByName(sim, request->capture_return_town);
        if (town == 0U) {
            (void)fprintf(stderr, "capture return: unknown town %s\n",
                          request->capture_return_town);
            return false;
        }
        return CaptureReturnTrip(sim, town, request->capture_return_days);
    }
    if (request->capture_creature_media &&
        strcmp(request->capture_creature_family, "goblins") == 0) {
        sim->player.location_id = sim->goblins.lair_settlement_id;
    } else if (request->capture_creature_dragon) {
        sim->player.location_id = sim->dragon.lair_settlement_id;
        sim->dragon.omen_days_remaining = 2;
        sim->goblins.tribute_phase = CC_GOBLIN_TRIBUTE_TO_DRAGON;
        if (strcmp(request->capture_creature_family, "dragon-whelp") == 0) {
            sim->dragon.life_stage = CC_DRAGON_STAGE_WHELP;
        } else if (strcmp(request->capture_creature_family,
                          "dragon-wanderer") == 0) {
            sim->dragon.life_stage = CC_DRAGON_STAGE_WANDERER;
        } else if (strcmp(request->capture_creature_family,
                          "dragon-deep-wyrm") == 0) {
            sim->dragon.life_stage = CC_DRAGON_STAGE_DEEP_WYRM;
        }
    } else if (request->capture_creature_media) {
        for (int32_t settlement = 0; settlement < sim->settlement_count;
             ++settlement) {
            if (sim->settlements[settlement].id != sim->player.location_id) {
                continue;
            }
            sim->settlements[settlement].stock[CC_GOOD_FOOD] = 32;
            break;
        }
    }
    if (request->capture_dragon_cave) {
        sim->player.location_id = sim->dragon.lair_settlement_id;
        sim->goblins.tribute_phase = CC_GOBLIN_TRIBUTE_TO_DRAGON;
        sim->goblins.tribute_target_id = sim->dragon.lair_settlement_id;
        sim->goblins.tribute_days_remaining = 2;
    }
    if (request->capture_road_fork || request->capture_map_case || request->capture_dragon_hoard_map) {
        sim->player.location_id = sim->settlements[1].id;
    }
    if (request->capture_known_prices) {
        for (int32_t i = 0; i < sim->settlement_count; ++i) {
            CcSettlement *town = &sim->settlements[i];
            if (strcmp(town->name, "Silverwick") != 0) continue;
            int32_t today = sim->current_day;
            CcReturnRecordSeen(sim, town->id);
            sim->return_memory.towns[i].seen_day = today > 26 ? today - 26 : 0;
            /* The live market moved after the company left; the map case
               must still show the old prices. */
            town->price[CC_GOOD_BREAD] += 4;
            town->price[CC_GOOD_WHEAT] += 3;
            int32_t slot = CC_MAX_GOSSIP - 1;
            sim->gossip[slot] = (CcGossip){
                .event_id = CcMakeId(CC_ENTITY_EVENT, 990001U),
                .origin_id = town->id,
                .day = today > 3 ? today - 3 : today,
                .kind = CC_EVENT_SHORTAGE
            };
            (void)snprintf(sim->gossip[slot].text, sizeof(sim->gossip[slot].text),
                           "Bread is short in %s.", town->name);
            for (int32_t c = 0; c < CcSimGossipCarrierCapacity(sim); ++c) {
                CcGossipCarrier *carrier = &sim->gossip_carriers[c];
                if (carrier->id == 0U) continue;
                carrier->stories |= UINT32_C(1) << (uint32_t)slot;
                carrier->told_player |= UINT32_C(1) << (uint32_t)slot;
                carrier->versions[slot].confidence = 60;
                break;
            }
            break;
        }
    }
    if (request->capture_town || request->capture_town_arrival || request->capture_shop) {
        sim->player.location_id = sim->settlements[request->capture_town_index].id;
    }
    if (request->capture_town_state) {
        CcSettlement *town = &sim->settlements[request->capture_town_index];
        bool village = strcmp(argv[6], "village") == 0 ||
                       strcmp(argv[6], "winter") == 0 ||
                       strcmp(argv[6], "wet") == 0;
        if (village) {
            sim->current_day = strcmp(argv[6], "winter") == 0 ? 306 :
                               strcmp(argv[6], "wet") == 0 ? 98 : 96;
        }
        town->security = 75;
        town->prosperity = strcmp(argv[6], "thriving") == 0 ? 85 : 45;
        town->hunger = 10;
        town->fire_damage = 0;
        town->last_fire_day = 0;
        town->service_project = CC_SERVICE_NONE;
        town->service_project_days = 0;
        if (strcmp(argv[6], "burnt") == 0 || strcmp(argv[6], "rebuilding") == 0) {
            town->fire_damage = 60;
            town->last_fire_day = sim->current_day;
            town->stock[CC_GOOD_WOOD] = strcmp(argv[6], "rebuilding") == 0 ? 12 : 0;
            town->stock[CC_GOOD_STONE] = 12;
            town->stock[CC_GOOD_TOOLS] = 12;
            town->prosperity = 25;
        }
        if (strcmp(argv[6], "lawless") == 0) town->security = 15;
        if (strcmp(argv[6], "hungry") == 0) {
            town->hunger = 70;
            town->stock[CC_GOOD_BREAD] = 0;
            town->stock[CC_GOOD_WHEAT] = 0;
        }
        CcSettlementBuildingsSync(sim, town);
        if (village) {
            /* A staged neighbourhood for visual review: the same saved house
             * records go through the ordinary renderer in each weather state. */
            CcSettlementBuildingsSetFire(sim, town, 25);
            town->last_fire_day = sim->current_day - 20;
            for (int32_t h = 0; h < town->building_count; ++h) {
                CcBuildingState *house = &town->buildings[h];
                house->last_change_day = sim->current_day;
                if (house->plot_id == 10U) {
                    house->built_day = sim->current_day - 8;
                    house->upkeep = 96;
                }
                if (house->plot_id == 11U) house->upkeep = 20;
                if (house->plot_id == 12U ||
                    (house->fire_damage > 0 && house->fire_damage < 75)) {
                    house->repair_progress = 40;
                    house->last_repair_day = sim->current_day;
                }
            }
        }
        for (int32_t a = 0; a < sim->kingdom_count; ++a) {
            for (int32_t b = 0; b < sim->kingdom_count; ++b) {
                sim->diplomacy[a][b] = CC_DIPLOMACY_PEACE;
            }
        }
    }
    if (request->capture_witness || request->capture_character) {
        for (int32_t situation = 0; situation < sim->situation_count;
             ++situation) {
            if (sim->situations[situation].status != CC_SITUATION_ACTIVE) {
                continue;
            }
            const CcCharacter *character = CcSimSituationAffectedCharacter(
                sim, &sim->situations[situation]);
            if (character == NULL) continue;
            sim->player.location_id = character->current_settlement_id;
            break;
        }
    }
    return true;
}

static bool CcCapturePrepareDungeon(const CcCaptureRequest *request, CcSim *sim)
{
    if (request->capture_underroad && sim->dungeon_count > 0) {
        sim->player.location_id = sim->dungeons[0].settlement_id;
        sim->carriage.location_id = sim->player.location_id;
        sim->player.cargo[CC_GOOD_FOOD] = 6;
        sim->player.cargo[CC_GOOD_TOOLS] = 2;
        sim->player.cargo[CC_GOOD_WEAPONS] = 1;
        CcCommand enter = {
            .kind = CC_COMMAND_BEGIN_DUNGEON_EXPEDITION,
            .target_id = sim->dungeons[0].id
        };
        char setup_error[192];
        (void)CcSimApply(sim, &enter, setup_error, sizeof(setup_error));
        for (int32_t room = 0; room <= 11; ++room) {
            sim->dungeons[0].rooms[room].state_flags |=
                CC_DUNGEON_ROOM_DISCOVERED;
        }
        sim->dungeons[0].links[29].flags |= CC_DUNGEON_LINK_DISCOVERED;
        sim->dungeon_expedition.current_room = 9;
        sim->dungeon_expedition.turns_elapsed = 8;
        sim->dungeon_expedition.days_elapsed = 1;
        sim->dungeon_expedition.light_remaining = 10;
        sim->dungeon_expedition.noise = 3;
        sim->dungeon_expedition.strain = 28;
        sim->dungeon_expedition.maximum_depth = 2;
        sim->dungeon_expedition.encounter_kind =
            CC_DUNGEON_ENCOUNTER_TITHE_KEEPERS;
        sim->dungeon_expedition.encounter_reaction = 6;
        sim->dungeon_expedition.encounter_room = 9;
    }
    return true;
}

static bool CcCaptureEnterWorld(const CcCaptureRequest *request, CcCaptureScene *scene)
{
    if (request->capture_world) {
        const CcRoute *route = OpenWorldRouteFromSettlement(
            scene->sim, scene->sim->player.location_id);
        if (route != NULL) {
            (void)EnterOpenWorldAtRoadGate(scene->sim, scene->local, route->id);
            scene->local->world_carriage.camera_weight = 1.0f;
        }
    }
    return true;
}

static bool CcCapturePrepareDeparture(const CcCaptureRequest *request, CcCaptureScene *scene)
{
    if (request->capture_opening) {
        BeginOpening(scene->local);
        (*scene->view) = VIEW_LOCAL;
    }
    if (request->capture_carriage || request->capture_carriage_target) {
        memset(scene->sim->player.cargo, 0, sizeof(scene->sim->player.cargo));
        scene->sim->player.cargo[CC_GOOD_BREAD] = 8;
    }
    if (request->capture_carriage) {
        RepositionHero(scene->local, LOCAL_CARRIAGE_BAY, false);
        scene->local->agent.world_target = CC_LOCAL_WORLD_TARGET_CARRIAGE;
        scene->local->course.alarm_countdown = 1000.0f;
    }
    if (request->capture_underroad) {
        scene->local->site_kind = CC_LOCAL_SITE_DUNGEON;
        RepositionHero(
            scene->local,
            (Vector2){CC_LOCAL_SITE_ENTRANCE_X - 3.0f,
                      CC_LOCAL_SITE_ENTRANCE_Z}, false);
    }
    if (request->capture_carriage_target) {
        (void)CcLocalAgentApproachWorldTarget(
            &scene->local->agent, CC_LOCAL_WORLD_TARGET_CARRIAGE);
        scene->local->course.alarm_countdown = 1000.0f;
    }
    if (request->capture_road_fork || request->capture_road_departure) {
        const CcRoute *route = SelectedOutgoingRoute(scene->sim, (*scene->selected));
        if (route != NULL) {
            (void)EnterOpenWorldAtRoadGate(scene->sim, scene->local, route->id);
            scene->local->world_carriage.camera_weight = request->capture_road_departure ?
                request->capture_road_zoom_weight : 1.0f;
            scene->local->world_carriage.camera_target =
                scene->local->world_carriage.camera_weight;
            scene->local->road_choice_active = true;
            scene->local->departure = (CcClientDepartureTransition){
                .phase = CC_CLIENT_DEPARTURE_READY,
                .town_progress = 1.0f,
                .road_book_progress = request->capture_road_departure ?
                    request->capture_road_zoom_weight : 1.0f,
            };
            scene->local->convoy.phase = CC_LOCAL_CONVOY_ROAD;
            scene->local->convoy.phase_progress = scene->local->departure.road_book_progress;
            scene->local->convoy.pace = 0.0f;
            if (request->capture_road_fork) PositionOpenWorldDeparture(scene->sim, scene->local);
            if (request->capture_road_departure) {
                PositionOpenWorldDeparture(scene->sim, scene->local);
                if (request->capture_road_zoom_weight < 1.0f) {
                    scene->local->convoy.pace = 0.72f;
                    scene->local->world_carriage.pace = scene->local->convoy.pace;
                }
            }
        }
        scene->local->fork_turn_progress = 1.0f;
    }
    return true;
}

/* The arrival progress at which the carriage has rolled `distance` world
   units in from the gate along this town's own carriage path. */
/* The arrival progress at which the carriage is this far along the lane in
   from the gate. */
static float ConvoyArrivalProgressAt(float distance)
{
    Vector2 path[CC_LOCAL_CARRIAGE_PATH_POINT_CAPACITY];
    int32_t count = ConvoyTownPath(true, path);
    ConvoyYardTurn turn = ConvoyYardTurnFor(path, count, true,
        CcLocalRoadHorseLongitudinalOffsetInternal());
    float total = turn.length + turn.lane - turn.creep;
    return total > distance ? distance / total : 0.30f;
}

static bool CcCapturePrepareLocal(const CcCaptureRequest *request, CcCaptureScene *scene)
{
    uint32_t walk_cycle_mask = 0;
    if (request->capture_requests) {
        scene->local->book_page = 5;
        scene->local->book_offset = 0;
        scene->local->want_scroll = 0.0f;
    }
    if (request->capture_dragon_cave) {
        scene->local->site_kind = CC_LOCAL_SITE_DRAGON_CAVE;
        RepositionHero(
            scene->local,
            (Vector2){CC_LOCAL_SITE_ENTRANCE_X - 3.0f,
                      CC_LOCAL_SITE_ENTRANCE_Z}, false);
        CcLocalAgentSetScene(&scene->local->agent, CC_LOCAL_SCENE_ROAD);
        scene->local->course.scene = CC_LOCAL_SCENE_ROAD;
        scene->local->course.alarm_countdown = 1000.0f;
    }
    if (request->capture_golden || request->capture_town || request->capture_atmosphere) {
        RepositionHero(
            scene->local,
            request->capture_town ? (Vector2){request->capture_town_x, request->capture_town_z} :
                           (Vector2){44.25f, 28.85f},
            false);
        scene->local->agent.facing_yaw = -0.35f;
        scene->local->course.alarm_countdown = 1000.0f;
    }
    if (request->capture_town_arrival) {
        BeginTownArrivalState(scene->local);
        scene->local->convoy.phase_progress =
            request->capture_town_arrival_progress >= 0.0f ?
                request->capture_town_arrival_progress :
                ConvoyArrivalProgressAt(
                    CcLocalTownEstablishingSubjectDistance());
        SetConvoyTownPose(&scene->local->convoy);
        /* Stage the town the way the game does as the carriage rolls in. */
        CcReturnDigest digest;
        if (CcReturnDigestBuild(scene->sim, scene->sim->player.location_id,
                                &digest)) {
            CcReturnSceneCuesBuild(&digest, &scene->local->return_scene);
            CcLocalReturnStagingPlace(scene->sim, &scene->local->return_scene);
        }
    }
    if (request->capture_return) {
        /* Frame the gate passage itself: every staged cue (the fresh
           banner, the shuttered booth, the bare stall, the extra hungry
           figure, the camp on the horizon, the gate-side smoke) sits by
           the gate the company is still walking through, not deeper in
           the coach court the default arrival progress settles into. */
        BeginTownArrivalState(scene->local);
        scene->local->convoy.phase_progress = ConvoyArrivalProgressAt(
            CcLocalTownEstablishingSubjectDistance());
        SetConvoyTownPose(&scene->local->convoy);
        CcReturnDigest digest;
        if (CcReturnDigestBuild(scene->sim, scene->sim->player.location_id, &digest)) {
            CcReturnSceneCuesBuild(&digest, &scene->local->return_scene);
            CcLocalReturnStagingPlace(scene->sim, &scene->local->return_scene);
        }
    }
    if (request->capture_face) {
        if (request->capture_face_view == 3) {
            RepositionHero(scene->local, (Vector2){64.0f, 31.0f}, false);
            scene->local->agent.facing_yaw = -0.32f;
        } else {
            scene->local->market_interior = true;
            CcLocalAgentInit(&scene->local->agent, (Vector2){4.60f, 5.10f}, true);
            CcLocalCombatSetTeam(&scene->local->agent, CC_COMBAT_PLAYER);
            scene->local->agent.facing_yaw = 0.14f +
                (request->capture_face_view == 1 ? -0.38f :
                 request->capture_face_view == 2 ? 1.42f :
                 request->capture_face_view == 4 ? PI : 0.0f);
        }
        CcLocalAgentSetMorphology(&scene->local->agent, CC_MORPHOLOGY_BIPED,
                                  scene->local->market_interior);
        scene->local->course.alarm_countdown = 1000.0f;
    }
    if (request->capture_room) {
        RepositionHero(scene->local,
                       (Vector2){request->capture_room_x, request->capture_room_z}, false);
        scene->local->agent.facing_yaw = -0.18f;
        scene->local->course.alarm_countdown = 1000.0f;
    }
    if (request->capture_creature_media) {
        if (request->capture_creature_horse) {
            BeginRoadTravelState(scene->sim, scene->local);
        } else if (request->capture_creature_dragon ||
                   strcmp(request->capture_creature_family, "goblins") == 0) {
            scene->local->site_kind = request->capture_creature_dragon ?
                CC_LOCAL_SITE_DRAGON_CAVE : CC_LOCAL_SITE_GOBLIN_CAVE;
            RepositionHero(
                scene->local,
                (Vector2){CC_LOCAL_SITE_ENTRANCE_X -
                              (request->capture_creature_dragon ? 12.0f : 7.0f),
                          CC_LOCAL_SITE_ENTRANCE_Z}, false);
            CcLocalAgentSetScene(&scene->local->agent, CC_LOCAL_SCENE_ROAD);
            scene->local->course.scene = CC_LOCAL_SCENE_ROAD;
            scene->local->course.alarm_countdown = 1000.0f;
        } else {
            bool animal_view =
                strcmp(request->capture_creature_family, "animals") == 0 ||
                strcmp(request->capture_creature_family, "cow") == 0 ||
                strcmp(request->capture_creature_family, "sheep") == 0;
            Vector2 creature_view = animal_view ?
                (Vector2){59.5f, 40.0f} : (Vector2){24.5f, 49.5f};
            RepositionHero(scene->local, creature_view, false);
            scene->local->agent.facing_yaw = -0.18f;
            scene->local->course.alarm_countdown = 1000.0f;
        }
    }
    if (request->capture_road || request->capture_parley) {
        BeginRoadLocalState(scene->sim, scene->local, request->capture_road);
        if (request->capture_road && scene->argc >= 4 && strcmp(scene->argv[3], "focused") == 0) {
            (void)CcLocalCourseSelectPlayerTarget(&scene->local->course, &scene->local->agent, 0);
        }
    }
    if (request->capture_road_news) {
        /* The storybook travel view, where the news was met. */
        BeginRoadTravelState(scene->sim, scene->local);
        scene->local->travel_time_blend = 0.0f;
        scene->local->travel_fast_forward = false;
        scene->local->world_carriage.storybook_travel = true;
        scene->local->world_carriage.camera_weight = 0.0f;
        scene->local->world_carriage.camera_target = 0.0f;
        UpdateRoadNews(scene->sim, scene->local, false);
        (*scene->view) = VIEW_LOCAL;
    }
    if (request->capture_travel || request->capture_route_sight ||
        request->capture_mine_road || request->capture_mine_road_reverse) {
        BeginRoadTravelState(scene->sim, scene->local);
        scene->local->travel_time_blend = request->capture_storybook ? request->storybook_blend :
                                   request->capture_route_sight ? 1.0f : 0.0f;
        scene->local->travel_fast_forward = scene->local->travel_time_blend > 0.5f;
        scene->local->world_carriage.storybook_travel = !request->capture_route_sight;
        scene->local->world_carriage.camera_weight = scene->local->travel_time_blend;
        scene->local->world_carriage.camera_target = scene->local->travel_time_blend;
    }
    if (request->capture_pony_book || request->capture_pony_encounter || request->capture_pony_swap) {
        int32_t pony = 0;
        while (pony == scene->sim->pony_company.team[0] || pony == scene->sim->pony_company.team[1]) pony++;
        scene->sim->pony_company.ponies[pony].route_id = scene->sim->journey.route_id;
        char pony_error[160];
        CcCommand meet = {.kind = CC_COMMAND_MEET_PONY, .target_id = (CcId)pony + 1U};
        if (!CcSimApply(scene->sim, &meet, pony_error, sizeof(pony_error))) {
            (void)fprintf(stderr, "Pony capture: %s\n", pony_error);
            return false;
        }
        if (request->capture_pony_swap || request->capture_pony_book) {
            CcPony *p = &scene->sim->pony_company.ponies[pony];
            scene->sim->player.cargo[CcPonyQuestGood(p)] = p->quest_amount;
            if (!CheckPonyInterface(scene->sim, scene->local, pony)) return false;
            if (request->capture_pony_book) {
                queued_key_press[KEY_ONE] = true;
                if (!HandlePonyInput(NULL, scene->sim, scene->local, VIEW_LOCAL, (ContextAction){0},
                                     pony_error, sizeof(pony_error))) return false;
            }
        }
        if (request->capture_pony_book) {
            (*scene->view) = VIEW_CARRIAGE;
            scene->local->carriage_tab = CARRIAGE_PONIES;
        }
        scene->local->convoy.pace = 0.0f;
        scene->local->world_carriage.pace = 0.0f;
    }
    if (request->capture_road_arrival) {
        if (EnterOpenWorldAtRoadGate(
                scene->sim, scene->local, scene->sim->journey.route_id)) {
            scene->local->convoy.pace = 0.48f;
            BeginRoadBookArrivalState(scene->sim, scene->local);
            scene->local->arrival.road_book_progress =
                1.0f - request->capture_road_zoom_weight;
            scene->local->arrival.phase = CC_CLIENT_ARRIVAL_ROAD_BOOK;
            scene->local->world_carriage.camera_weight = request->capture_road_zoom_weight;
            scene->local->world_carriage.camera_target = request->capture_road_zoom_weight;
            (void)PositionOpenWorldArrival(scene->sim, scene->local);
            scene->local->world_carriage.storybook_travel = request->capture_storybook_arrival;
            scene->local->world_carriage.arrival_travel_weight = 1.0f;
            scene->local->world_carriage.camera_heading_yaw = scene->local->world_carriage.heading_yaw;
        }
    }
    if (request->capture && !request->capture_world && !request->capture_interior && !request->capture_shop &&
        !request->capture_walk_cycle &&
        !request->capture_jump && !request->capture_defense && !request->capture_downclimb &&
        !request->capture_navigation && !request->capture_limbs && !request->capture_dojo &&
        !request->capture_action_reel && !request->capture_gameplay_reel &&
        !request->capture_encounter && !request->capture_travel && !request->capture_route_sight &&
        !request->capture_road_news &&
        !request->capture_road_fork &&
        !request->capture_road_zoom &&
        !request->capture_road &&
        !request->capture_parley && !request->capture_carriage &&
        !request->capture_carriage_target &&
        !request->capture_golden && !request->capture_town &&
        !request->capture_town_arrival &&
        !request->capture_atmosphere &&
        !request->capture_face && !request->capture_room && !request->capture_creature_media) {
        scene->local->course.alarm_countdown = 1000.0f;
        for (int32_t frame = 0; frame < 1500; ++frame) {
            CcLocalCourseUpdate(&scene->local->course, &scene->local->agent, scene->sim,
                                1.0f / 60.0f);
        }
    }
    if (request->capture_character && scene->local->course.situation_witness_active) {
        RepositionHero(
            scene->local,
            (Vector2){scene->local->course.situation_witness.position.x + 1.15f,
                      scene->local->course.situation_witness.position.z + 0.88f},
            false);
        scene->local->conversation_character_id =
            scene->local->course.situation_witness_character_id;
        scene->local->conversation_situation_id =
            scene->local->course.situation_witness_id;
        Vector3 toward_witness = {
            scene->local->course.situation_witness.position.x -
                scene->local->agent.position.x,
            0.0f,
            scene->local->course.situation_witness.position.z -
                scene->local->agent.position.z,
        };
        scene->local->agent.facing_yaw = atan2f(
            toward_witness.x, toward_witness.z);
        scene->local->course.situation_witness.facing_yaw = atan2f(
            -toward_witness.x, -toward_witness.z);
    }
    if (request->capture_jump) {
        scene->local->course.alarm_countdown = 1000.0f;
        scene->local->agent.facing_yaw = 0.25f * PI;
        (void)CcLocalAgentJump(&scene->local->agent);
        for (int32_t frame = 0; frame < 27; ++frame) {
            CcLocalAgentUpdate(&scene->local->agent, 1.0f / 60.0f, false);
        }
    }
    if (request->capture_action_reel) PrepareActionReel(scene->local, &scene->state->action_reel);
    if (request->capture_gameplay_reel) {
        PrepareGameplayReel(scene->sim, scene->local, &scene->state->gameplay_reel, scene->selected,
                            scene->selected_situation, scene->view, scene->return_view);
    }
    if (request->capture_downclimb) {
        CcLocalAgentInit(&scene->local->agent, (Vector2){3.50f, 6.20f}, false);
        (void)CcLocalAgentSetExactTarget(
            &scene->local->agent, (Vector3){3.50f, 0.0f, 7.50f}, false);
        for (int32_t frame = 0; frame < 1200; ++frame) {
            CcLocalAgentUpdate(&scene->local->agent, 1.0f / 60.0f, false);
            if (!scene->local->agent.exact_target_valid && scene->local->agent.grounded &&
                fabsf(scene->local->agent.position.y - 1.65f) < 0.01f) break;
        }
        (void)CcLocalAgentSetExactTarget(
            &scene->local->agent, (Vector3){3.50f, 0.0f, 6.20f}, false);
        for (int32_t frame = 0; frame < 600; ++frame) {
            CcLocalAgentUpdate(&scene->local->agent, 1.0f / 60.0f, false);
            if (scene->local->agent.climbing_down &&
                scene->local->agent.climb_progress >= 0.55f) break;
        }
    }
    if (request->capture_defense) {
        CcLocalCourseBindRaiderCompany(&scene->local->course, scene->sim);
        CcLocalCourseRaiseAlarmNear(&scene->local->course, &scene->local->agent);
        (void)CcLocalCourseSelectPlayerTarget(&scene->local->course,
                                               &scene->local->agent, 0);
        (void)CcLocalCourseUsePlayerSkill(
            &scene->local->course, &scene->local->agent, CC_COMBAT_SKILL_CRUSHING_BLOW);
        int32_t fighting_frames = 0;
        bool captured_skill_impact = false;
        for (int32_t frame = 0; frame < 9000 && !captured_skill_impact;
             ++frame) {
            CcLocalAgentUpdate(&scene->local->agent, 1.0f / 60.0f, false);
            CcLocalCourseUpdate(&scene->local->course, &scene->local->agent, scene->sim,
                                1.0f / 60.0f);
            fighting_frames = scene->local->course.alarm_active &&
                              !scene->local->course.raiders_retreating &&
                              scene->local->course.raider_resolve <
                                  scene->local->course.raider_initial_resolve ?
                              fighting_frames + 1 : 0;
            captured_skill_impact =
                scene->local->agent.humanoid.action == CC_HUMANOID_ACTION_STRIKE &&
                scene->local->agent.combat.active_skill ==
                    CC_COMBAT_SKILL_CRUSHING_BLOW &&
                scene->local->agent.humanoid.action_time >= 0.54f;
        }
        (void)printf("defense capture: alarm %d retreat %d resolve %d wins %d fight frames %d skill impact %d origin %.2f,%.2f guards %.2f,%.2f raiders %.2f,%.2f\n",
                     scene->local->course.alarm_active,
                     scene->local->course.raiders_retreating,
                     scene->local->course.raider_resolve,
                     scene->local->course.defenses_completed, fighting_frames,
                     captured_skill_impact,
                     scene->local->course.combat_origin.x,
                     scene->local->course.combat_origin.z,
                     scene->local->course.runners[0].agent.position.x,
                     scene->local->course.runners[0].agent.position.z,
                     scene->local->course.raiders[0].position.x,
                     scene->local->course.raiders[0].position.z);
    }
    if (request->capture_dojo) {
        scene->local->course.alarm_countdown = 1000.0f;
        CcLocalCourseRunner *swimmer = &scene->local->course.runners[0];
        CcLocalAgentInit(&swimmer->agent, (Vector2){13.90f, 9.78f}, false);
        swimmer->agent.crowned = false;
        swimmer->agent.tunic_color = swimmer->marker_color;
        (void)CcLocalAgentSetExactTarget(
            &swimmer->agent, (Vector3){9.40f, 0.0f, 9.72f}, false);
        for (int32_t frame = 0; frame < 420; ++frame) {
            CcLocalCourseUpdate(&scene->local->course, &scene->local->agent, scene->sim,
                                1.0f / 60.0f);
            if (swimmer->agent.swimming && frame > 90) break;
        }
    }
    if (request->capture_interior) {
        scene->local->market_interior = true;
        scene->local->shop_building_index =
            CcLocalPlaceProfileForSettlement(CcSimSettlement(scene->sim,
                scene->sim->player.location_id))->primary_building;
        CcLocalAgentInit(&scene->local->agent, (Vector2){4.60f, 5.10f}, true);
    }
    if (request->capture_limbs) {
        CcLocalAgentSetMorphology(&scene->local->agent, CC_MORPHOLOGY_BIPED, false);
        if (CcLocalAgentSetExactTarget(&scene->local->agent,
                                       (Vector3){5.10f, 0.0f, 4.80f}, false)) {
            for (int32_t frame = 0; frame < 120; ++frame) {
                CcLocalAgentUpdate(&scene->local->agent, 1.0f / 60.0f, false);
                if (frame > 30 &&
                    (scene->local->agent.humanoid.feet[0].contact ==
                         CC_HUMANOID_CONTACT_SWING ||
                     scene->local->agent.humanoid.feet[1].contact ==
                         CC_HUMANOID_CONTACT_SWING)) break;
            }
        }
    }
    if (request->capture_walk_cycle) {
        scene->local->market_interior = true;
        CcLocalAgentInit(&scene->local->agent, (Vector2){4.00f, 5.50f}, true);
        (void)CcLocalAgentSetExactTarget(&scene->local->agent,
                                         (Vector3){8.00f, 0.0f, 5.50f}, true);
        for (int32_t frame = 0; frame < 1200 && walk_cycle_mask != UINT32_C(0xff);
             ++frame) {
            CcLocalAgentUpdate(&scene->local->agent, 1.0f / 60.0f, true);
            float speed = sqrtf(scene->local->agent.velocity.x * scene->local->agent.velocity.x +
                                scene->local->agent.velocity.z * scene->local->agent.velocity.z);
            int32_t bin = (int32_t)floorf(scene->local->agent.humanoid.phase * 8.0f) & 7;
            uint32_t bit = UINT32_C(1) << bin;
            if (speed > 0.25f && (walk_cycle_mask & bit) == 0) {
                scene->state->walk_cycle_frames[bin] = scene->local->agent;
                walk_cycle_mask |= bit;
            }
        }
        if (walk_cycle_mask != UINT32_C(0xff)) {
            (void)fprintf(stderr, "could not sample every walk pose (mask 0x%02x)\n",
                          walk_cycle_mask);
            return false;
        }
        scene->local->agent = scene->state->walk_cycle_frames[0];
    }
    if (request->capture_navigation &&
        CcLocalAgentSetExactTarget(&scene->local->agent, (Vector3){3.50f, 0.0f, 7.50f},
                                   false)) {
        for (int32_t frame = 0; frame < 600; ++frame) {
            CcLocalAgentUpdate(&scene->local->agent, 1.0f / 60.0f, false);
            if (!scene->local->agent.grounded && scene->local->agent.position.y > 0.65f) break;
        }
    }
    if (request->capture_gate_voice) {
        /* The moment the game opens the voice: the carriage rolls in
           through the staged gate (the same pose as --capture-return) and
           reaches the resident waiting at the staging's speaker spot. A
           town without a staged spot in reach hears it after parking. */
        BeginTownArrivalState(scene->local);
        scene->local->convoy.phase_progress = ConvoyArrivalProgressAt(
            CcLocalTownEstablishingSubjectDistance());
        SetConvoyTownPose(&scene->local->convoy);
        StageReturnScene(scene->sim, scene->local);
        scene->local->gate_voice_offered_at_gate = false;
        if (!OfferGateVoiceAtGate(NULL, scene->sim, scene->local, false)) {
            int32_t selected = 0;
            char parked[128];
            FinishTownArrivalState(scene->sim, scene->local, &selected,
                                   parked, sizeof(parked));
            BeginGateVoice(NULL, scene->sim, scene->local, false);
        }
        if (!scene->local->gate_voice_open) {
            (void)fprintf(stderr, "Nobody at the gate has news of a change.\n");
            return false;
        }
        for (int32_t turn = 0; turn < request->capture_gate_turns; ++turn) {
            if (!scene->local->gate_voice.more ||
                !CcGateVoiceNext(scene->sim, &scene->local->gate_voice)) break;
            GateVoiceSpeak(NULL, scene->sim, scene->local, false);
        }
        (void)printf("gate voice: %s: %s\n", scene->local->gate_voice.speaker,
                     scene->local->gate_voice.line);
    }
    return true;
}

static bool CcCapturePrepareUX(const CcCaptureRequest *request, CcCaptureScene *scene)
{
    if (request->capture_shop) {
        const CcLocalPlaceProfile *profile = CcLocalPlaceProfileForSettlement(
            CcSimSettlement(scene->sim, scene->sim->player.location_id));
        const CcLocalShop *shop = CcLocalShopForGood(profile, request->capture_shop_good);
        if (shop == NULL) return false;
        CcLocalLanePoint approach = CcLocalShopApproach(profile, shop);
        scene->local->adventure_ui = true;
        scene->local->course.automatic_alarm = false;
        scene->local->market_interior = !request->capture_shop_front;
        RepositionHero(scene->local, request->capture_shop_front ?
            (Vector2){approach.x, approach.z} : (Vector2){6.55f, 3.15f},
            !request->capture_shop_front);
        scene->local->shop_building_index = shop->building_index;
        scene->local->trade_mode = 0;
        scene->local->trade_good = request->capture_shop_good;
        scene->local->trade_quantity = 2;
        *scene->view = request->capture_shop_front || request->capture_shop_interior ?
            VIEW_LOCAL : VIEW_TRADE;
        *scene->return_view = VIEW_LOCAL;
        return true;
    }
    if (request->capture_road_carriage) {
        int32_t opening = OpeningSituationIndex(scene->sim);
        const CcSituation *offer = opening >= 0 ? &scene->sim->situations[opening] : NULL;
        const CcRoute *road = NULL;
        for (int32_t i = 0; i < scene->sim->route_count; ++i)
            if (scene->sim->routes[i].from_id == scene->sim->player.location_id) {
                road = &scene->sim->routes[i];
                break;
            }
        CcId destination = road != NULL ?
            RouteOtherEnd(road, scene->sim->player.location_id) : 0U;
        if (offer == NULL || destination == 0U || road == NULL) return false;
        const CcSettlement *place = CcSimSettlement(scene->sim, destination);
        if (place == NULL || strcmp(place->name, "Gloamgate") != 0) return false;
        char error[192] = "";
        CcCommand listen = {.kind = CC_COMMAND_CHARACTER_RESPONSE,
                            .target_id = offer->id,
                            .amount = CC_CHARACTER_RESPONSE_LISTEN};
        CcCommand pledge = listen;
        pledge.amount = CC_CHARACTER_RESPONSE_PLEDGE_HELP;
        CcCommand travel = {.kind = CC_COMMAND_TRAVEL,
                            .target_id = destination};
        if (!CcSimApply(scene->sim, &listen, error, sizeof(error)) ||
            !CcSimApply(scene->sim, &pledge, error, sizeof(error)) ||
            scene->sim->player.cargo[CC_GOOD_BREAD] != 8 ||
            !CcSimApply(scene->sim, &travel, error, sizeof(error))) return false;
        BeginRoadTravelState(scene->sim, scene->local);
        scene->local->carriage_inspection_road = true;
        (*scene->view) = VIEW_CARRIAGE;
        return true;
    }
    if (request->capture_ux && request->capture_ux_view >= 21 && request->capture_ux_view <= 24) {
        scene->local->adventure_ui = true;
        if (request->capture_ux_view == 23) {
            *scene->view = VIEW_LEDGER;
            scene->local->book_page = 4;
        }
        if (request->capture_ux_view == 24) {
            const CcCharacter *jory=CcSimMineEvidenceContact(scene->sim);
            CcId evidence=scene->sim->event_count > 0 ? scene->sim->events[0].id : 1U;
            scene->sim->mine.lead_event_id=evidence;
            scene->sim->mine.lead_source_id=jory != NULL ? jory->id : scene->sim->player.id;
            scene->sim->mine.lead_day=scene->sim->current_day-2;
            scene->sim->mine.survey_event_id=evidence;
            scene->sim->mine.survey_read_day=scene->sim->current_day-1;
            scene->sim->mine.survey_observed_day=scene->sim->current_day-1;
            scene->sim->mine.report_event_id=evidence;
            scene->sim->mine.report_recipient_id=jory != NULL ? jory->id : scene->sim->player.id;
            scene->sim->mine.report_day=scene->sim->current_day;
            scene->sim->mine.report_kind=CC_MINE_RETURN_HAUL;
            scene->sim->mine.report_good=CC_GOOD_GOLD;
            scene->sim->mine.report_quantity=2;
            scene->sim->mine.reported_encounter_outcome=CC_MINE_ENCOUNTER_BARGAINED;
            *scene->view=VIEW_LEDGER;
            scene->local->book_page=2;
            scene->local->book_offset=2;
        }
        return InitializeOpenWorld(scene->sim, scene->local, false);
    }
    if (request->capture_ux && request->capture_ux_view >= 25 && request->capture_ux_view <= 30) {
        /* Explicitly staged economic cases, not a claimed ordinary playthrough. */
        CcSim *sim = scene->sim;
        LocalState *local = scene->local;
        CcSettlement *town = CcSimSettlementMutable(sim, CcOvenCourtPlace(sim)->id);
        if (town == NULL) return false;
        sim->player.location_id = town->id;
        sim->carriage.location_id = town->id;
        sim->player.accepted_situation_id = 0U;
        town->service_mask |= UINT32_C(1) << CC_SERVICE_BAKERY;
        town->production[CC_GOOD_BREAD] = 12;
        town->stock[CC_GOOD_BREAD] = 0;
        town->stock[CC_GOOD_WHEAT] = 0;
        if (request->capture_ux_view == 27 || request->capture_ux_view == 30) {
            town->service_mask &= ~(UINT32_C(1) << CC_SERVICE_BAKERY);
            town->stock[CC_GOOD_WHEAT] = 24;
        }
        if (request->capture_ux_view == 28) {
            town->stock[CC_GOOD_BREAD] = 8;
            town->stock[CC_GOOD_WHEAT] = 24;
        }
        CcLocalBindPlace(sim);
        local->adventure_ui = true;
        local->opening_step = CC_LOCAL_OPENING_COMPLETE;
        local->course.automatic_alarm = false;
        CcLocalLanePoint oven = CcLocalOvenCourtAnchor(CcLocalPlaceProfileForSettlement(town));
        RepositionHero(local, (Vector2){oven.x, oven.z + 1.1f}, false);
        (void)CcLocalWorldUpdate(&local->course, &local->agent, sim, 0.2f, false, true);
        *scene->view = VIEW_LOCAL;
        if (request->capture_ux_view > 25) {
            char error[192];
            CcCommand inspect = {.kind = CC_COMMAND_OBSERVE_OVEN_COURT, .target_id = town->id};
            if (!CcSimApply(sim, &inspect, error, sizeof(error)) || !CcOvenCourtRead(sim, &local->oven_observation)) return false;
            local->oven_note_event = CcOvenCourtNote(sim, 0)->id;
            local->book_page = 3;
            local->book_offset = 0;
            *scene->view = VIEW_LEDGER;
        }
        if (request->capture_ux_view == 29) {
            /* A later supply change does not edit the acquired note. */
            town->stock[CC_GOOD_WHEAT] = 24;
            *scene->view = VIEW_LEDGER;
            local->book_page = 3; local->book_offset = 0;
        }
        return true;
    }
    if (request->capture_ux) {
        scene->local->adventure_ui = true;
        scene->local->course.automatic_alarm = false;
        RepositionHero(scene->local, (Vector2){44.25f, 28.85f}, false);
        (void)CcLocalWorldUpdate(&scene->local->course, &scene->local->agent, scene->sim, 0.2f, false, true);
        if (request->capture_ux_view >= 31 && request->capture_ux_view <= 33) {
            /* Deliberately staged reading fixtures, not evidence of a journey. */
            *scene->view = VIEW_CARRIAGE;
            scene->local->carriage_tab = CARRIAGE_OVERVIEW;
            scene->local->opening_step = CC_LOCAL_OPENING_COMPLETE;
            scene->local->carriage_overview_scroll =
                request->capture_ux_view == 32 ? 100000.0f : 0.0f;
            for (int good = 0; good < CC_GOOD_COUNT; ++good)
                scene->sim->player.cargo[good] = request->capture_ux_view == 33 ? 0 : 1;
            scene->sim->player.cargo_capacity = CC_GOOD_COUNT + 10;
            if (request->capture_ux_view == 33) scene->sim->player.accepted_situation_id = 0U;
        }
        if (request->capture_ux_view == 1 || request->capture_ux_view == 3) {
            scene->local->market_interior = true;
            const CcLocalPlaceProfile *profile = CcLocalPlaceProfileForSettlement(
                CcSimSettlement(scene->sim, scene->sim->player.location_id));
            scene->local->shop_building_index = CcLocalShopAt(profile,
                request->capture_ux_view == 3 ? CC_LOCAL_SHOP_BAKERY :
                CC_LOCAL_SHOP_GRAIN_MERCHANT)->building_index;
            RepositionHero(scene->local, (Vector2){4.5f, 4.2f}, true);
        }
        if (request->capture_ux_view == 2) {
            scene->local->conversation_character_id = scene->local->course.situation_witness_character_id;
            scene->local->conversation_situation_id = scene->local->course.situation_witness_id;
            scene->local->conversation_object = scene->local->course.situation_witness_character_id;
            scene->local->conversation_position = scene->local->course.situation_witness.position;
            RepositionHero(scene->local, (Vector2){scene->local->course.situation_witness.position.x + 1.4f,
                scene->local->course.situation_witness.position.z + 0.4f}, false);
            (*scene->view) = VIEW_CHARACTER;
        }
        if (request->capture_ux_view == 13 || request->capture_ux_view == 14) {
            for (int32_t i = 0; i < scene->sim->character_count; ++i) {
                const CcCharacter *person = &scene->sim->characters[i];
                if (person->current_settlement_id != scene->sim->player.location_id ||
                    person->activity == CC_CHARACTER_ACTIVITY_TRAVELLING || CcCharacterAgeYears(scene->sim, person) < 16) continue;
                scene->local->conversation_character_id = person->id;
                scene->local->conversation_situation_id = 0U;
                scene->local->conversation_gossip_source = false;
                if (person->id == scene->local->course.situation_witness_character_id) {
                    scene->local->conversation_object = person->id;
                    scene->local->conversation_position = scene->local->course.situation_witness.position;
                    RepositionHero(scene->local, (Vector2){scene->local->conversation_position.x + 1.15f,
                        scene->local->conversation_position.z + 0.88f}, false);
                    scene->local->agent.facing_yaw = atan2f(-1.15f, -0.88f);
                }
                char capture_error[192];
                if (!ApplyCommand(NULL, scene->sim, (CcCommand){.kind = CC_COMMAND_EXCHANGE_GOSSIP,
                    .target_id = person->id}, capture_error, sizeof(capture_error))) return false;
                (*scene->view) = VIEW_CHARACTER;
                if (request->capture_ux_view == 14 && core_conversation.model != NULL) {
                    CcSpeech opening;
                    if (!ClientConversationSpeech(scene->sim, scene->local, &opening)) return false;
                    CcCoreConversationStep(&core_conversation, 1000U);
                    if (!ClientStartChat(scene->sim, scene->local, 5U)) return false;
                    CcCoreConversationStep(&core_conversation, 1000U);
                    CcCoreConversationAdvance(&core_conversation, 1000U, 40.0f);
                }
                break;
            }
        }
        if (request->capture_ux_view == 3) { (*scene->view) = VIEW_TRADE; scene->local->trade_good = CC_GOOD_FOOD; scene->local->trade_quantity = 2; }
        if (request->capture_ux_view == 15 || request->capture_ux_view == 16) {
            scene->sim->player.location_id = scene->sim->settlements[1].id;
            scene->sim->carriage.location_id = scene->sim->player.location_id;
            if (request->capture_ux_view == 16) scene->sim->settlements[1].service_mask &= ~(UINT32_C(1) << CC_SERVICE_BAKERY);
            CcBakerySupportPlan plan = CcSimBakerySupportPlan(scene->sim, scene->sim->player.location_id);
            for (int good = 0; good < CC_GOOD_COUNT; ++good) scene->sim->player.cargo[good] = plan.cargo[good];
            scene->sim->player.coins = 100;
            (*scene->view) = VIEW_TRADE;
            scene->local->trade_mode = 3;
        }
        if (request->capture_ux_view >= 17 && request->capture_ux_view <= 19) {
            scene->sim->player.location_id = scene->sim->settlements[1].id;
            scene->sim->carriage.location_id = scene->sim->player.location_id;
            scene->sim->player.coins = 400;
            if (request->capture_ux_view >= 18) {
                char error[192];
                CcCommand fund = {.kind = CC_COMMAND_FUND_GRAIN_SUPPLY, .target_id = scene->sim->player.location_id};
                if (!CcSimApply(scene->sim, &fund, error, sizeof(error))) return false;
                for (int day = 0; day < 90 && scene->sim->grain_supplies[1].shipment_id == 0; ++day)
                    CcSimAdvanceDays(scene->sim, 1);
                CcId route_id = scene->sim->grain_supplies[1].route_id;
                for (int r = 0; r < scene->sim->route_count; ++r) {
                    if (scene->sim->routes[r].id != route_id) continue;
                    scene->sim->routes[r].condition = 0;
                    scene->sim->routes[r].closed = true;
                }
                if (request->capture_ux_view == 19) {
                    CcSimAdvanceDays(scene->sim, 14);
                    for (int r = 0; r < scene->sim->route_count; ++r) {
                        if (scene->sim->routes[r].id != route_id) continue;
                        scene->sim->routes[r].condition = 80;
                        scene->sim->routes[r].closed = false;
                    }
                    CcSimAdvanceDays(scene->sim, 180);
                }
            }
            (*scene->view) = VIEW_TRADE;
            scene->local->trade_mode = 4;
        }
        if (request->capture_ux_view == 20) {
            (*scene->view) = VIEW_LEDGER;
            scene->local->book_page = 0;
        }
        if (request->capture_ux_view >= 15 && request->capture_ux_view <= 19) {
            const CcLocalPlaceProfile *profile = CcLocalPlaceProfileForSettlement(
                CcSimSettlement(scene->sim, scene->sim->player.location_id));
            scene->local->market_interior = true;
            scene->local->shop_building_index = CcLocalShopAt(profile,
                request->capture_ux_view <= 16 ? CC_LOCAL_SHOP_BAKERY :
                CC_LOCAL_SHOP_GRAIN_MERCHANT)->building_index;
            RepositionHero(scene->local, (Vector2){4.5f, 4.2f}, true);
        }
        if (request->capture_ux_view == 35) { (*scene->view) = VIEW_LEDGER; scene->local->book_page = 4; scene->local->book_offset = 0; }
        if (request->capture_ux_view == 4) { (*scene->view) = VIEW_LEDGER; scene->local->book_page = 0; }
        if (request->capture_ux_view == 11 || request->capture_ux_view == 12) {
            (*scene->view) = VIEW_CARRIAGE;
            scene->local->carriage_tab = CARRIAGE_PONIES;
            int32_t pony = scene->sim->pony_company.team[0];
            if (request->capture_ux_view == 12) {
                for (int32_t i = 0; i < CC_PONY_COUNT; ++i) {
                    if (i != scene->sim->pony_company.team[0] && i != scene->sim->pony_company.team[1]) {
                        pony = i;
                        break;
                    }
                }
            }
            scene->sim->pony_company.ponies[pony].seen = true;
            scene->sim->pony_company.ponies[pony].bond = 3;
            scene->sim->pony_company.ponies[pony].quests_completed = 2;
            scene->sim->pony_company.ponies[pony].releases = request->capture_ux_view == 12 ? 1 : 0;
            scene->sim->pony_company.ponies[pony].last_seen_route = scene->sim->routes[0].id;
        }
        if (request->capture_ux_view == 5) (*scene->view) = VIEW_LOCAL;
        if (request->capture_ux_view == 6) (*scene->view) = VIEW_SITUATIONS;
        if (request->capture_ux_view >= 7 && request->capture_ux_view <= 9) {
            (void)InitializeOpenWorld(scene->sim, scene->local, false);
            (*scene->selected) = FirstOutgoingRouteIndex(scene->sim);
            const CcRoute *route = SelectedOutgoingRoute(scene->sim, (*scene->selected));
            if (route == NULL) return false;
            if (request->capture_ux_view == 7) {
                (void)EnterOpenWorldAtRoadGate(scene->sim, scene->local, route->id);
                scene->local->road_choice_active = true;
                scene->local->departure = (CcClientDepartureTransition){.phase = CC_CLIENT_DEPARTURE_READY,
                    .town_progress = 1, .road_book_progress = 1};
                scene->local->convoy.phase = CC_LOCAL_CONVOY_ROAD;
                PositionOpenWorldDeparture(scene->sim, scene->local);
                (*scene->view) = VIEW_ROADS;
            } else {
                CcCommand travel = {.kind = CC_COMMAND_TRAVEL,
                    .target_id = RouteOtherEnd(route, scene->sim->player.location_id)};
                char capture_error[192];
                if (!ApplyCommand(NULL, scene->sim, travel, capture_error, sizeof(capture_error))) return false;
                if (request->capture_ux_view == 9) {
                    for (int32_t site = 0; site < scene->sim->road_site_count; ++site) {
                        if (scene->sim->road_sites[site].route_id != route->id) continue;
                        scene->sim->carriage.progress_milli = route->from_id == scene->sim->journey.origin_id ?
                            scene->sim->road_sites[site].progress_milli : 1000 - scene->sim->road_sites[site].progress_milli;
                        scene->sim->journey.elapsed_subticks = (int32_t)((int64_t)scene->sim->journey.total_subticks *
                            scene->sim->carriage.progress_milli / 1000);
                        break;
                    }
                }
                BeginRoadTravelState(scene->sim, scene->local);
                (*scene->view) = VIEW_LOCAL;
            }
        }
        if (scene->argc >= 6) scene->preferences->text_size = atoi(scene->argv[5]) == 2 ? 2 : 0;
    }
    return true;
}

static bool CcCapturePrepareMessage(const CcCaptureRequest *request, CcCaptureScene *scene, char *message, size_t message_size)
{
    if (request->capture_golden) {
        (void)snprintf(message, message_size, "Town square.");
    } else if (request->capture_town || request->capture_town_arrival) {
        (void)snprintf(message, message_size, "%s plan.",
                       CcSettlementFunctionName(
                           scene->sim->settlements[request->capture_town_index].function));
    } else if (request->capture_return) {
        (void)snprintf(message, message_size, "%s, %d days away.",
                       CcSimSettlement(scene->sim, scene->sim->player.location_id)->name,
                       request->capture_return_days);
    } else if (request->capture_atmosphere) {
        (void)snprintf(message, message_size, "%s.",
                       CcLocalAtmosphereName(request->capture_atmosphere_preset));
    } else if (request->capture_face) {
        (void)snprintf(message, message_size,
                       "Same character model.");
    } else if (request->capture_room) {
        (void)snprintf(message, message_size, "Town view.");
    } else if (request->capture_creature_media) {
        (void)snprintf(message, message_size, "Creature settlement.");
    }
    if (request->capture_night) {
        if (!StageNightStop(scene->sim, message, message_size)) return false;
        BeginRoadTravelState(scene->sim, scene->local);
        *scene->view = VIEW_LOCAL;
        (void)snprintf(message, message_size, "Night falls on the road.");
        return true;
    }
    if (request->capture_spoils) {
        BeginRoadLocalState(scene->sim, scene->local, true);
        scene->local->agent.combat.health = 73.0f;
        if (!ResolveRoadVictory(NULL, scene->sim, scene->local, message,
                                message_size)) return false;
        *scene->view = VIEW_LOCAL;
    }
    if (request->capture_road) {
        (void)snprintf(message, message_size, "Break the company line.");
    } else if (request->capture_parley) {
        (void)snprintf(message, message_size, "Speak with the captain.");
    } else if (request->capture_travel || request->capture_route_sight) {
        (void)snprintf(message, message_size, "Travelling.");
    }
    if(request->capture_mine_road||request->capture_mine_road_reverse) {
        scene->local->adventure_ui=true;
        (*scene->view)=VIEW_LOCAL;
        (void)snprintf(message,message_size,"Low Silver Pit road landmark.");
    }
    if(request->capture_mine_yard || request->capture_mine_level) {
        const CcRoadSite *site=CcMineSite(scene->sim);
        const CcRoute *road=CcSimRoute(scene->sim,site->route_id);
        scene->sim->player.location_id=road->from_id; scene->sim->carriage.location_id=road->from_id;
        char mine_error[192];
        CcCommand travel={.kind=CC_COMMAND_TRAVEL,.target_id=road->to_id};
        if(!CcSimApply(scene->sim,&travel,mine_error,sizeof(mine_error))) return false;
        scene->sim->journey.elapsed_subticks=(int32_t)(((int64_t)scene->sim->journey.total_subticks*site->progress_milli+999)/1000);
        scene->sim->carriage.progress_milli=(int32_t)((int64_t)scene->sim->journey.elapsed_subticks*1000/scene->sim->journey.total_subticks);
        scene->sim->pony_company.encounter=-1;
        CcCommand visit={.kind=CC_COMMAND_VISIT_MINE,.target_id=site->id};
        if(!CcSimApply(scene->sim,&visit,mine_error,sizeof(mine_error))) return false;
        if(request->capture_mine_yard) {
            scene->sim->player.cargo[CC_GOOD_BREAD]=3;
            scene->sim->player.cargo[CC_GOOD_MEAT]=2;
            scene->sim->player.cargo[CC_GOOD_WOOL]=1;
            scene->sim->player.cargo[CC_GOOD_PAPER]=1;
            scene->sim->player.cargo[CC_GOOD_WEAPONS]=1;
        }
        if(request->capture_mine_level) {
            scene->sim->mine.phase=CC_MINE_LEVEL;
            scene->sim->mine.x=request->capture_mine_offer||request->capture_mine_contest?25:15;
            scene->sim->mine.y=request->capture_mine_offer||request->capture_mine_contest?16:9;
            scene->sim->mine.light=18;scene->sim->mine.seen=63;
            scene->local->mine_view_phase=CC_MINE_LEVEL;
            scene->local->mine_facing=request->capture_mine_offer?1:2;
            if(request->capture_mine_offer) {
                (void)snprintf(message,message_size,
                    "The goblin haulers wait in the lower passage.");
            }
            if(request->capture_mine_contest) {
                scene->sim->mine.contest_active=true;
                CcLocalCourseStageMineEncounter(&scene->local->course,
                    &scene->local->agent,scene->sim);
                scene->local->mine_combat_active=true;
                (void)snprintf(message,message_size,
                    "The Silverwick haulers defend their carried load.");
            }
        }
        (*scene->view)=VIEW_LOCAL;
        if(!request->capture_mine_offer&&!request->capture_mine_contest)
            (void)snprintf(message,message_size,"Click the mine mouth to enter.");
    }
    return true;
}

#else
#define CcCaptureSceneAbort(...) ((void)0)
#define CcCapturePrepareJourney(...) ((void)0)
#define CcCapturePrepareWorld(...) true
#define CcCapturePrepareDungeon(...) true
#define CcCaptureEnterWorld(...) true
#define CcCapturePrepareDeparture(...) true
#define CcCapturePrepareLocal(...) true
#define CcCapturePrepareUX(...) true
#define CcCapturePrepareMessage(...) true
#endif
