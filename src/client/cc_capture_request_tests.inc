/* Parse capture requests before opening a window or loading a save. */
static int RunCaptureRequestRegression(void)
{
    CcCaptureRequest request = {0};
    char *normal[] = {"crownless"};
    if (!CcCaptureRequestParse(1, normal, &request) || request.capture)
        return ClientRegressionFailure("Normal startup must select play mode.");
    char *plain[] = {"crownless", "--capture", "proof.png"};
    if (!CcCaptureRequestParse(3, plain, &request) || !request.capture ||
        strcmp(request.capture_path, "proof.png") != 0)
        return ClientRegressionFailure("A plain capture must retain its output path.");
    char *road_carriage[] = {"crownless", "--capture-road-carriage", "road-carriage.png"};
    if (!CcCaptureRequestParse(3, road_carriage, &request) || !request.capture ||
        !request.capture_road_carriage ||
        strcmp(request.capture_path, "road-carriage.png") != 0)
        return ClientRegressionFailure("Road carriage capture must retain its exact journey scene.");
    char *ux[] = {"crownless", "--capture-ux", "14", "ux.png", "1040", "2"};
    if (!CcCaptureRequestParse(6, ux, &request) || !request.capture_ux ||
        !request.capture || request.capture_ux_view != 14 ||
        strcmp(request.capture_path, "ux.png") != 0)
        return ClientRegressionFailure("UX capture must retain its view and path.");
    ux[2] = "21";
    if (!CcCaptureRequestParse(6, ux, &request))
        return ClientRegressionFailure("Campaign capture must be available.");
    ux[2] = "23";
    if (!CcCaptureRequestParse(6, ux, &request))
        return ClientRegressionFailure("Ledger capture must be available.");
    char *mine_notes[] = {"crownless", "--capture-ux", "24", "mine-notes.png", "390", "844"};
    if (!CcCaptureRequestParse(6, mine_notes, &request) ||
        !request.capture_ux || request.capture_ux_view != 24 ||
        strcmp(request.capture_path, "mine-notes.png") != 0)
        return ClientRegressionFailure("Mine notes capture must retain its portrait fixture.");
    for (int32_t scene = 25; scene <= 30; ++scene) {
        char number[8];
        (void)snprintf(number, sizeof(number), "%d", scene);
        ux[2] = number;
        if (!CcCaptureRequestParse(6, ux, &request) || request.capture_ux_view != scene)
            return ClientRegressionFailure("Oven Court captures must retain the economic case.");
    }
    for (int32_t scene = 31; scene <= 35; ++scene) {
        char number[8];
        (void)snprintf(number, sizeof(number), "%d", scene);
        ux[2] = number;
        if (!CcCaptureRequestParse(6, ux, &request) || request.capture_ux_view != scene)
            return ClientRegressionFailure("Carriage and settings captures retain their selected layouts.");
    }
    ux[2] = "36";
    if (CcCaptureRequestParse(6, ux, &request))
        return ClientRegressionFailure("UX capture must enforce its view range.");
    char *shop[] = {"crownless", "--capture-shop", "4", "10", "stone.png"};
    if (!CcCaptureRequestParse(5, shop, &request) || !request.capture_shop ||
        !request.capture || request.capture_town_index != 4 ||
        request.capture_shop_good != CC_GOOD_STONE || strcmp(request.capture_path, "stone.png") != 0)
        return ClientRegressionFailure("Shop capture must retain its town, goods and output path.");
    shop[1] = "--capture-shop-interior";
    if (!CcCaptureRequestParse(5, shop, &request) || !request.capture_shop_interior)
        return ClientRegressionFailure("Shop interior capture must retain its selected shop.");
    shop[2] = "6";
    if (CcCaptureRequestParse(5, shop, &request))
        return ClientRegressionFailure("Shop capture must use a real town.");
    shop[2] = "0";
    shop[3] = "12";
    if (CcCaptureRequestParse(5, shop, &request) || CcCaptureRequestParse(4, shop, &request))
        return ClientRegressionFailure("Shop capture must name a stocked good and a frame path.");
    char *storybook[] = {"crownless", "--capture-storybook", "0.25", "0.75", "story.png"};
    if (!CcCaptureRequestParse(5, storybook, &request) || !request.capture ||
        !request.capture_storybook || request.storybook_progress != 0.25f ||
        request.storybook_blend != 0.75f || strcmp(request.capture_path, "story.png") != 0)
        return ClientRegressionFailure("Storybook capture must retain both scene settings.");
    storybook[2] = "nan";
    if (CcCaptureRequestParse(5, storybook, &request))
        return ClientRegressionFailure("Storybook progress must be finite.");
    char *arrival[] = {"crownless", "--capture-road-arrival", "0.5", "arrival.png"};
    if (!CcCaptureRequestParse(4, arrival, &request) || !request.capture ||
        !request.capture_road_arrival || !request.capture_road_zoom ||
        request.capture_road_zoom_weight != 0.5f ||
        strcmp(request.capture_path, "arrival.png") != 0)
        return ClientRegressionFailure("Road arrival must retain the zoom capture alias.");
    char *return_capture[] = {"crownless", "--capture-return", "4", "365",
                              "Gloamgate", "return.png"};
    if (!CcCaptureRequestParse(6, return_capture, &request) || !request.capture ||
        !request.capture_return || request.capture_return_seed != 4U ||
        request.capture_return_days != 365 ||
        strcmp(request.capture_return_town, "Gloamgate") != 0 ||
        strcmp(request.capture_path, "return.png") != 0)
        return ClientRegressionFailure("Return capture must retain its seed, days, town, and path.");
    return_capture[3] = "3651";
    if (CcCaptureRequestParse(6, return_capture, &request))
        return ClientRegressionFailure("Return capture must enforce its days range.");
    return_capture[3] = "-1";
    if (CcCaptureRequestParse(6, return_capture, &request))
        return ClientRegressionFailure("Return capture must reject negative days.");
    return_capture[3] = "365";
    char *road_news[] = {"crownless", "--capture-road-news", "4", "365",
                         "witnessed", "smoke.png"};
    if (!CcCaptureRequestParse(6, road_news, &request) || !request.capture ||
        !request.capture_road_news || request.capture_road_news_seed != 4U ||
        request.capture_road_news_days != 365 ||
        request.capture_road_news_channel != CC_ROAD_NEWS_WITNESSED ||
        strcmp(request.capture_path, "smoke.png") != 0)
        return ClientRegressionFailure("Road news capture must retain its seed, days, channel, and path.");
    road_news[4] = "heard";
    if (CcCaptureRequestParse(6, road_news, &request))
        return ClientRegressionFailure("Road news capture must name told, read, or witnessed.");
    char *return_short[] = {"crownless", "--capture-return", "4", "365", "Gloamgate"};
    if (CcCaptureRequestParse(5, return_short, &request))
        return ClientRegressionFailure("Return capture must require a frame path.");
    if (!CcCaptureRequestParse(1, normal, &request) || request.capture ||
        request.capture_road_arrival || request.capture_storybook ||
        request.capture_return || request.capture_road_news)
        return ClientRegressionFailure("Each parse must reset the previous request.");
    (void)puts("PASS capture requests: play, paths, views, scene settings, and ranges");
    return 0;
}

static int capture_test_images;
static char capture_test_last_path[768];

static void RecordCaptureFrame(const char *path)
{
    capture_test_images += 1;
    (void)snprintf(capture_test_last_path, sizeof(capture_test_last_path), "%s", path);
}

static int RunCaptureFrameRegression(void)
{
    struct {
        CcCaptureRequest request;
        int frames;
        int images;
        const char *last_path;
    } cases[] = {
        {{.capture = true}, 3, 1, "frame"},
        {{.capture = true, .capture_ux = true}, 90, 1, "frame"},
        {{.capture = true, .capture_road = true}, 45, 1, "frame"},
        {{.capture = true, .capture_pony_encounter = true}, 45, 1, "frame"},
        {{.capture = true, .capture_pony_swap = true}, 45, 1, "frame"},
        {{.capture = true, .capture_character = true}, 120, 1, "frame"},
        {{.capture = true, .capture_walk_cycle = true}, 10, 8, "frame-07.png"},
        {{.capture = true, .capture_creature_reel = true}, 47, 45, "frame-044.png"},
        {{.capture = true, .capture_gameplay_reel = true}, 6, 4, "frame-003.png"},
        {{.capture = true, .capture_action_reel = true}, 6, 4, "frame-003.png"},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CcCaptureState state = {0};
        capture_test_images = 0;
        capture_test_last_path[0] = '\0';
        cases[i].request.capture_path = "frame";
        for (int frame = 1; frame <= cases[i].frames; ++frame) {
            state.gameplay_reel.complete = frame == cases[i].frames;
            state.action_reel.complete = frame == cases[i].frames;
            bool finished = CcCaptureAfterFrame(&cases[i].request, &state, RecordCaptureFrame);
            if (finished != (frame == cases[i].frames))
                return ClientRegressionFailure("Capture must finish on the expected frame.");
            if (frame <= 2 && capture_test_images != 0)
                return ClientRegressionFailure("Capture must wait for its warmup frames.");
        }
        if (capture_test_images != cases[i].images ||
            strcmp(capture_test_last_path, cases[i].last_path) != 0)
            return ClientRegressionFailure("Capture image counts and filenames must match.");
    }
    CcCaptureRequest normal = {0};
    CcCaptureState state = {0};
    capture_test_images = 0;
    for (int frame = 0; frame < 125; ++frame) {
        if (CcCaptureAfterFrame(&normal, &state, RecordCaptureFrame))
            return ClientRegressionFailure("Normal play must keep its frame loop running.");
    }
    if (capture_test_images != 0 || state.capture_frames != 0)
        return ClientRegressionFailure("Normal play must keep capture state idle.");
    (void)puts("PASS capture frames: warmup, timing, paths, reels, and normal play");
    return 0;
}

static bool CaptureSceneShowsView(const CcCaptureScene *scene, ClientView expected)
{
    return scene->view != NULL && *scene->view == expected;
}

static int RunCaptureSceneRegression(void)
{
    static CcSim sim;
    CcSimInit(&sim, UINT32_C(0xc0a71a9e));
    CcCaptureRequest request = {0};
    uint64_t before = CcSimHash(&sim);
    if (!CcCapturePrepareWorld(&request, &sim, NULL) ||
        !CcCapturePrepareDungeon(&request, &sim) || CcSimHash(&sim) != before)
        return ClientRegressionFailure("Normal startup must preserve its simulation state.");
    request.capture_town = true;
    request.capture_town_index = 2;
    if (!CcCapturePrepareWorld(&request, &sim, NULL) ||
        sim.player.location_id != sim.settlements[2].id)
        return ClientRegressionFailure("Town capture must use the requested settlement.");
    static LocalState local;
    ResetLocalState(&local);
    ClientView view = VIEW_LOCAL, return_view = VIEW_LOCAL;
    CcCaptureScene scene = {.sim = &sim, .local = &local,
        .view = &view, .return_view = &return_view};
    request = (CcCaptureRequest){.capture_shop = true,
        .capture_town_index = 4, .capture_shop_good = CC_GOOD_STONE};
    if (!CcCapturePrepareWorld(&request, &sim, NULL) ||
        !CcCapturePrepareUX(&request, &scene) || !local.market_interior ||
        !CaptureSceneShowsView(&scene, VIEW_TRADE) || LocalActiveShop(&sim, &local) == NULL ||
        LocalActiveShop(&sim, &local)->kind != CC_LOCAL_SHOP_STONECUTTER)
        return ClientRegressionFailure("Shop capture must open the selected shop and its trade panel.");
    request.capture_shop_front = true;
    if (!CcCapturePrepareUX(&request, &scene) || local.market_interior ||
        !CaptureSceneShowsView(&scene, VIEW_LOCAL))
        return ClientRegressionFailure("Shop front capture must show the street door.");
    CcSimInit(&sim, UINT32_C(0xc0a71a9e));
    request = (CcCaptureRequest){.capture_underroad = true};
    if (!CcCapturePrepareDungeon(&request, &sim) ||
        !sim.dungeon_expedition.active ||
        sim.dungeon_expedition.current_room != 9 ||
        sim.player.location_id != sim.dungeons[0].settlement_id)
        return ClientRegressionFailure("Underroad capture must enter its prepared expedition.");
    (void)puts("PASS capture scenes: normal state, town selection, and expedition setup");
    return 0;
}

static int RunCapturePresentationRegression(void)
{
    CcCaptureRequest request = {0};
    CcCaptureState state = {0};
    CcCapturePresentation play = CcCapturePresentationFor(&request, &state, true);
    if (!play.adventure_ui || !play.navigation || !play.accept_input || !play.update_convoy ||
        !play.local_panels || !play.combat_status || !play.feedback || !play.save_feedback ||
        !play.context_actions || !play.commands || play.message_step != 0.0f)
        return ClientRegressionFailure("Normal play must retain its input and presentation.");
    char *ux[] = {"crownless", "--capture-ux", "5", "menu.png", "1040"};
    CcCaptureWindow window = {.width = 1280, .height = 760,
        .minimum_width = 1280, .minimum_height = 760, .fps = 60};
    if (!CcCaptureRequestParse(5, ux, &request) ||
        !CcCaptureConfigureWindow(&request, 5, ux, &window) ||
        window.width != 1040 || window.height != 620 ||
        window.minimum_width != 1040 || window.minimum_height != 620 || window.fps != 60)
        return ClientRegressionFailure("UX capture must retain its window dimensions.");
    FrontendState frontend = {.screen = FRONTEND_PLAYING};
    CcCaptureConfigureFrontend(&request, &frontend);
    if (frontend.screen != FRONTEND_PAUSED)
        return ClientRegressionFailure("Menu capture must open the pause screen.");
    const struct { char *width; int32_t pixels, height; } sizes[] = {
        {"1040", 1040, 620}, {"1200", 1200, 700}, {"1280", 1280, 720},
        {"1600", 1600, 900}, {"1920", 1920, 1080}};
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        ux[4] = sizes[i].width;
        if (!CcCaptureConfigureWindow(&request, 5, ux, &window) ||
            window.width != sizes[i].pixels || window.height != sizes[i].height)
            return ClientRegressionFailure("UX capture must cover every supported desktop size.");
    }
    char *invalid_widths[] = {"1000", "1280px", "", "999999999999999999999999", "-1040"};
    for (size_t i = 0; i < sizeof(invalid_widths) / sizeof(invalid_widths[0]); ++i) {
        ux[4] = invalid_widths[i];
        if (CcCaptureConfigureWindow(&request, 5, ux, &window))
            return ClientRegressionFailure("UX capture must require a supported numeric width.");
    }
    char *mine[] = {"crownless", "--capture-mine-yard", "mine.png", "844", "390"};
    if (!CcCaptureRequestParse(5, mine, &request) ||
        !CcCaptureConfigureWindow(&request, 5, mine, &window) ||
        window.width != 844 || window.height != 390 ||
        window.minimum_width != 844 || window.minimum_height != 390)
        return ClientRegressionFailure("Mine capture must support a phone landscape frame.");
    mine[4] = "389";
    if (CcCaptureConfigureWindow(&request, 5, mine, &window))
        return ClientRegressionFailure("Mine capture must reject an unreadable landscape height.");
    char *mine_notes[]={"crownless","--capture-ux","24","mine-notes.png","390","844"};
    if(!CcCaptureRequestParse(6,mine_notes,&request)||
       !CcCaptureConfigureWindow(&request,6,mine_notes,&window)||
       window.width!=390||window.height!=844||window.minimum_width!=390||
       window.minimum_height!=844)
        return ClientRegressionFailure("Mine notes capture must support a phone portrait frame.");
    char *mine_offer[]={"crownless","--capture-mine-offer","offer.png"};
    if(!CcCaptureRequestParse(3,mine_offer,&request)||
       !request.capture_mine_offer||!request.capture_mine_level||!request.capture)
        return ClientRegressionFailure("Mine offer capture must stage the Lower Passage.");
    char *mine_contest[]={"crownless","--capture-mine-contest","contest.png"};
    if(!CcCaptureRequestParse(3,mine_contest,&request)||
       !request.capture_mine_contest||!request.capture_mine_level||!request.capture)
        return ClientRegressionFailure("Mine contest capture must stage local combat.");
    char *spoils[]={"crownless","--capture-spoils","spoils.png"};
    if(!CcCaptureRequestParse(3,spoils,&request)||
       !request.capture_spoils||!request.capture_encounter||!request.capture)
        return ClientRegressionFailure("Spoils capture must win the staged road fight.");
    char *night[]={"crownless","--capture-night","night.png"};
    if(!CcCaptureRequestParse(3,night,&request)||
       !request.capture_night||!request.capture_encounter||!request.capture)
        return ClientRegressionFailure("Night capture must stage a road stop.");
    char *mine_fight[]={"crownless","--capture-mine-fight","fight"};
    if(!CcCaptureRequestParse(3,mine_fight,&request)||
       !request.capture_mine_fight||!request.capture_mine_contest||!request.capture)
        return ClientRegressionFailure("Mine fight capture must run the staged combat.");
    char *mine_road_forward[]={"crownless","--capture-mine-road-forward","forward.png"};
    if(!CcCaptureRequestParse(3,mine_road_forward,&request)||
       !request.capture_mine_road||request.capture_mine_road_reverse||
       !request.capture||strcmp(request.capture_path,"forward.png")!=0||
       !CcCaptureNeedsRoadbook(&request)||
       !CcCapturePresentationFor(&request,&state,false).adventure_ui)
        return ClientRegressionFailure("Mine road capture must stage the forward route.");
    char *mine_road_reverse[]={"crownless","--capture-mine-road-reverse","reverse.png"};
    if(!CcCaptureRequestParse(3,mine_road_reverse,&request)||
       request.capture_mine_road||!request.capture_mine_road_reverse||
       !request.capture||strcmp(request.capture_path,"reverse.png")!=0)
        return ClientRegressionFailure("Mine road capture must stage the reverse route.");
    request = (CcCaptureRequest){.capture_gameplay_reel = true};
    state.gameplay_reel.stage = GAMEPLAY_REEL_QUEST_COMPLETE;
    play = CcCapturePresentationFor(&request, &state, false);
    if (play.combat_status || play.feedback || play.save_feedback || play.context_actions ||
        play.message_step != 1.0f / 15.0f)
        return ClientRegressionFailure("The final reel frame must retain its presentation timing.");
    (void)puts("PASS capture presentation: play, window sizes, menus, and reel completion");
    return 0;
}
