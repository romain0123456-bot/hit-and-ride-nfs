// Automated headless verification suite for Underground Moto (NFSU2 motorcycle conversion).
// Build & run on Linux:
//   clang++ -std=c++20 -O2 -fblocks -ffunction-sections -Wl,--gc-sections -include linux/shim/prefix.h -Ilinux/shim -iquote src \
//     tools/nfstest.cpp src/citygrid.cpp src/career.cpp src/track.cpp src/riders.cpp src/race.cpp src/rivals.cpp \
//     src/items.cpp src/crash.cpp src/music.cpp src/engine.cpp linux/system.cpp -lzstd -lpthread -lm -o /tmp/nfstest && /tmp/nfstest
#include "race.h"
#include "citygrid.h"
#include "person.h"
#include "music.h"
#include "camera.h"
#include "sound.h"
#ifndef __APPLE__
void Sound::stop(){}
#endif
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <set>
#include <string>
#include <unistd.h>

static int failures = 0;
#define CHECK(cond, fmt, ...) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL [%s:%d]: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
        failures++; \
    } \
} while (0)

int main() {
    // ---------------------------------------------------------------- 1. Tracks, Neon Bay City & Day/Sunset/Night
    const auto& tracks = trackList();
    CHECK(tracks.size() == 5, "expected 5 tracks, got %zu", tracks.size());
    CHECK(tracks[0].id == "city", "expected city first, got %s", tracks[0].id.c_str());
    std::set<std::string> ids;
    for (const auto& td : tracks) ids.insert(td.id);
    for (const char* req : {"city", "coast", "desert", "alpine", "nice"}) {
        CHECK(ids.count(req) == 1, "missing required track id: %s", req);
    }

    Track cityNight;
    cityNight.build(trackAtTime(tracks[0], TOD_NIGHT), "", nullptr);
    printf("[1] NICE — CÔTE D'AZUR street race route length = %.0f m, n = %d\n", cityNight.len, cityNight.n);
    CHECK(cityNight.len >= 4000.f && cityNight.len <= 10500.f, "unexpected city length %.1f", cityNight.len);
    for (int i = 0; i < cityNight.n; i++) {
        CHECK(std::isfinite(cityNight.p[i].x) && std::isfinite(cityNight.p[i].y) && std::isfinite(cityNight.y[i]),
              "non-finite track point at %d", i);
    }
    // Check all 6 named districts exist around the city loop
    std::set<std::string> districts;
    for (int i = 0; i < 60; i++) districts.insert(cityDistrictName(i / 60.f));
    CHECK(districts.size() == 6, "expected 6 named city districts, got %zu", districts.size());

    // Check Promenade des Anglais drag stretch (past Fabron turn) is smooth and fast
    float maxCurvDrag = 0.f;
    for (float s = 140.f; s <= 1140.f; s += 20.f) {
        maxCurvDrag = std::max(maxCurvDrag, fabsf(cityNight.val(cityNight.curv, s)));
    }
    printf("[1b] Promenade des Anglais drag stretch max curvature = %.5f rad/m\n", maxCurvDrag);
    CHECK(maxCurvDrag < 0.012f, "Promenade des Anglais drag section too curved: %.5f", maxCurvDrag);

    // Check continuous 24h Morning / Day / Evening / Night lighting cycle + TrackDef profiles
    TrackDef tdNight   = trackAtTime(tracks[0], TOD_NIGHT);
    TrackDef tdSunset  = trackAtTime(tracks[0], TOD_SUNSET);
    TrackDef tdDay     = trackAtTime(tracks[0], TOD_DAY);
    TrackDef tdMorning = trackAtTime(tracks[0], TOD_MORNING);
    DayLight dlMorn = evalDayCycle(6.5f, CITY);
    DayLight dlDay  = evalDayCycle(13.0f, CITY);
    DayLight dlEve  = evalDayCycle(19.1f, CITY);
    DayLight dlNgt  = evalDayCycle(23.5f, CITY);
    printf("[1c] 24h Cycle night factor: Matin=%.2f Jour=%.2f Soir=%.2f Nuit=%.2f | wet: Day=%.2f Night=%.2f\n",
           dlMorn.night, dlDay.night, dlEve.night, dlNgt.night, dlDay.wet, dlNgt.wet);
    CHECK(tdNight.night > 0.8f && tdNight.wet > 0.45f, "night profile mismatch (night=%.2f wet=%.2f)", tdNight.night, tdNight.wet);
    CHECK(tdSunset.night > 0.1f && tdSunset.night < 0.8f && tdSunset.wet < 0.65f, "sunset profile mismatch (night=%.2f wet=%.2f)", tdSunset.night, tdSunset.wet);
    CHECK(tdDay.night < 0.1f && tdDay.wet < 0.3f && tdDay.sun.x > 1.5f, "day profile mismatch (night=%.2f wet=%.2f sun=%.2f)", tdDay.night, tdDay.wet, tdDay.sun.x);
    CHECK(tdMorning.night > 0.05f && tdMorning.night < 0.65f, "morning profile mismatch (night=%.2f)", tdMorning.night);
    CHECK(dlNgt.starAmt > 0.7f && dlDay.starAmt < 0.05f && dlEve.sunCol.x > dlEve.sunCol.z * 1.4f, "24h dynamic sky/sun colors mismatch");
    CHECK(std::string(dayPhaseName(6.5f)) == "MATIN" && std::string(dayPhaseName(13.0f)) == "JOUR" &&
          std::string(dayPhaseName(19.1f)) == "SOIR" && std::string(dayPhaseName(23.5f)) == "NUIT",
          "dayPhaseName phase mapping mismatch");

    // ---------------------------------------------------------------- 2. Garage Tuning, Paints, Neons & Crew Perks
    Tuning stock{}, maxed{};
    for (int p = 0; p < UP_COUNT; p++) maxed.level[p] = 3;
    CHECK(stock.maxTanks() == 1 && maxed.maxTanks() == 4, "maxTanks scaling broken");
    BikeSpec b0 = tunedBike(0, stock, -1);
    BikeSpec b3 = tunedBike(0, maxed, -1);
    BikeSpec bApex = tunedBike(0, maxed, CREW_APEX);
    BikeSpec bJack = tunedBike(0, maxed, CREW_JACKALS);
    printf("[2] Bike 0 top: stock=%.1f km/h -> maxed=%.1f km/h (Apex=%.1f km/h), pull: %.2f -> %.2f (Jackals=%.2f)\n",
           b0.top() * 3.6f, b3.top() * 3.6f, bApex.top() * 3.6f, b0.pull, b3.pull, bJack.pull);
    CHECK(b3.top() > b0.top() + 5.f, "engine tuning did not raise top speed (%.1f vs %.1f)", b3.top(), b0.top());
    CHECK(b3.pull > b0.pull + 1.5f, "tuning did not raise pull (%.2f vs %.2f)", b3.pull, b0.pull);
    CHECK(b3.brake > b0.brake + 1.f, "brake tuning did not raise brake force");
    CHECK(b3.lean > b0.lean + 0.03f, "tire tuning did not raise corner lean grip");
    CHECK(b3.agile > b0.agile + 0.10f, "weight/tire tuning did not raise agility");
    CHECK(bApex.top() >= b3.top(), "CREW_APEX perk lowered top speed");
    CHECK(bJack.pull > b3.pull, "CREW_JACKALS perk did not boost launch pull");
    CHECK(paintList().size() >= 12, "expected >=12 underground paints, got %zu", paintList().size());
    CHECK(neonList().size() >= 9, "expected >=9 neon options, got %zu", neonList().size());
    CHECK(flameList().size() == 5, "expected 5 NOS flame options, got %zu", flameList().size());
    for (int ri = 0; ri < int(riderList().size()); ri++) {
        const auto& r = riderList()[size_t(ri)];
        CHECK(r.weapon == 0, "rider %s still has Road Rash weapon %d", r.name.c_str(), r.weapon);
        if (ri != COP()) {
            CHECK(r.crew >= 0 && r.crew < CREW_COUNT, "rider %s invalid crew %d", r.name.c_str(), r.crew);
        }
    }

    // ---------------------------------------------------------------- 3. Zero Road Rash Combat & Sprint Mode
    {
        Race r;
        r.mine = 2;
        r.playerTune = maxed;
        r.playerCrew = CREW_APEX;
        r.startMode(cityNight, MODE_SPRINT, 6, 1.f, 10, 7, 2200.f, 0.f);
        CHECK(r.item.empty(), "Road Rash pickups should be empty");
        CHECK(!r.strike(0, 1), "strike() should be disabled");
        Person driver;
        int combatEvents = 0;
        for (int i = 0; i < 75 * 120; i++) {
            r.events.clear();
            Input in = driver.press(r);
            in.hit = (i % 15 == 0);
            in.kick = (i % 23 == 0);
            r.step(in);
            for (const auto& e : r.events) {
                if (e.kind == SWING || e.kind == BLOW || e.kind == GRAB || e.kind == TAKE) combatEvents++;
            }
            if (r.b[0].done > 0) break;
        }
        printf("[3] SPRINT 2.2km done=%.2f s, place=%d, combatEvents=%d\n", r.b[0].done, r.b[0].place, combatEvents);
        CHECK(combatEvents == 0, "unexpected combat events: %d", combatEvents);
        CHECK(r.b[0].done > 0, "Sprint race did not finish within 75 s");
    }

    // ---------------------------------------------------------------- 4. Drag Mode (Manual Shifting + Perfect Shift)
    {
        Race r;
        r.mine = 3;
        r.playerTune = maxed;
        r.playerCrew = CREW_JACKALS;
        r.startMode(cityNight, MODE_DRAG, 4, 1.f, 0, 11, 1000.f, 60.f);
        // Verify gear does NOT auto-shift up when player (manual=true) doesn't press shiftUp
        for (int i = 0; i < 5 * 120; i++) {
            r.events.clear();
            Input in{};
            in.manual = true;
            in.throttle = 1.f;
            r.step(in);
        }
        CHECK(r.b[0].gear == 1, "Drag mode auto-shifted to gear %d without shiftUp!", r.b[0].gear);

        // Now run a proper Drag run with manual shifts in the green RPM zone
        r.startMode(cityNight, MODE_DRAG, 4, 1.f, 0, 11, 1000.f, 60.f);
        int perfects = 0;
        bool shiftedRecently = false;
        int cool = 0;
        for (int i = 0; i < 40 * 120; i++) {
            r.events.clear();
            Input in{};
            in.manual = true;
            in.throttle = (r.clock < 0) ? 0.65f : 1.f;
            if (r.clock > 0.2f && cool <= 0 && r.b[0].gear < 6 && r.b[0].rpm > 0.84f && r.b[0].rpm < 0.93f) {
                in.shiftUp = true;
                cool = 28;
                shiftedRecently = true;
            }
            if (cool > 0) cool--;
            if (r.clock > 2.0f && r.b[0].gear >= 3 && r.b[0].tanks > 0 && r.b[0].nitro <= 0) in.nitro = true;
            r.step(in);
            for (const auto& e : r.events) {
                if (e.kind == PERFECT_SHIFT && e.rider == 0) perfects++;
            }
            if (r.b[0].done > 0) break;
        }
        printf("[4] DRAG 1km done=%.2f s, gear=%d, perfectShifts=%d, place=%d\n",
               r.b[0].done, r.b[0].gear, perfects, r.b[0].place);
        CHECK(shiftedRecently && r.b[0].gear >= 4, "manual shifting failed in Drag (gear=%d)", r.b[0].gear);
        CHECK(perfects >= 2, "expected >=2 Perfect Shifts in Drag, got %d", perfects);
        CHECK(r.b[0].done > 0, "Drag race did not finish 1 km strip");
    }

    // ---------------------------------------------------------------- 5. Free Roam -> Seamless Street Outrun + Dedicated Outrun Mode
    {
        // 5a. Free Roam seamless street duel (in true 2D open-world Nice — Côte d'Azur!)
        const CityGrid& G5 = cityGrid();
        Race r;
        r.mine = 4;
        r.playerTune = maxed;
        r.playerCrew = CREW_APEX;
        r.startMode(cityNight, MODE_ROAM, 6, 0.f, 8, 5, 0.f, 0.f);
        CHECK(r.roam && r.mode == MODE_ROAM && r.openCity(), "Free Roam mode flags mismatch");
        float px0, pz0, py0, rx0, rz0, ry0;
        G5.edgePose(2, 120.f, 1, 0.f, px0, pz0, py0);
        G5.edgePose(2, 142.f, 1, 0.f, rx0, rz0, ry0);
        r.placeAt(r.b[0], px0, pz0, py0, 35.f);
        r.placeAt(r.b[1], rx0, rz0, ry0, 35.f);
        r.events.clear();
        { Input in{}; in.manual = true; in.throttle = 0.8f; r.step(in); }
        CHECK(r.nearRival == 1, "Free Roam did not detect nearby crew rival (nearRival=%d)", r.nearRival);
        bool started = r.challengeOutrun(r.nearRival, 200.f);
        CHECK(started && r.mode == MODE_ROAM && r.outrunRival == 1,
              "challengeOutrun() failed (started=%d mode=%d rival=%d)", started, r.mode, r.outrunRival);
        G5.edgePose(0, 340.f, 1, 0.f, px0, pz0, py0);
        G5.edgePose(0, 100.f, 1, 0.f, rx0, rz0, ry0);
        r.placeAt(r.b[0], px0, pz0, py0, 55.f);
        r.placeAt(r.b[1], rx0, rz0, ry0, 30.f);
        bool wonEv = false;
        for (int i = 0; i < 60; i++) {
            r.events.clear();
            Input in{}; in.manual = true; in.throttle = 1.f;
            r.step(in);
            for (const auto& e : r.events) if (e.kind == OUTRUN_WIN) wonEv = true;
            if (wonEv) break;
        }
        printf("[5a] FREE ROAM -> OUTRUN duel wonEv=%d, returnedToRoam=%d\n", int(wonEv), int(r.outrunRival < 0));
        CHECK(wonEv && r.outrunRival < 0, "Free Roam Outrun did not finish cleanly back to cruising");

        // 5b. Dedicated MODE_OUTRUN race
        r.startMode(cityNight, MODE_OUTRUN, 2, 0.f, 6, 9, 200.f, 200.f);
        CHECK(r.mode == MODE_OUTRUN && r.outrunRival == 1, "dedicated Outrun setup failed");
        r.place(r.b[0], 600.f, 0.f, 55.f);
        r.place(r.b[1], 380.f, 0.f, 30.f);
        r.b[0].prog = 600.f; r.b[1].prog = 380.f;
        bool dedWin = false;
        for (int i = 0; i < 60; i++) {
            r.events.clear();
            r.step(r.autopilot(0, 99, 99));
            for (const auto& e : r.events) if (e.kind == OUTRUN_WIN) dedWin = true;
            if (r.b[0].done > 0) break;
        }
        printf("[5b] DEDICATED OUTRUN result=%d, place=%d, done=%.2f s\n", r.outrunResult, r.b[0].place, r.b[0].done);
        CHECK(dedWin && r.outrunResult == 1 && r.b[0].done > 0 && r.b[0].place == 1, "dedicated Outrun win failed");
    }

    // ---------------------------------------------------------------- 6. Near-Miss & Style NOS Refill + Low-Speed Pitch Fix
    {
        const CityGrid& G6 = cityGrid();
        Race r;
        r.mine = 1;
        r.playerTune = maxed;
        r.playerCrew = CREW_APEX;
        r.startMode(cityNight, MODE_ROAM, 4, 0.f, 6, 3, 0.f, 0.f);
        r.b[0].tanks = 0;
        r.nosCharge = 85.f; // 0..100% scale
        // Put car 0 just ahead in adjacent lane on Promenade des Anglais so player passes within ~2 m at 38 m/s
        float px0, pz0, py0, cx0, cz0, cy0;
        G6.edgePose(2, 100.f, 1, 0.f, px0, pz0, py0);
        G6.edgePose(2, 128.f, 1, 2.05f, cx0, cz0, cy0);
        r.placeAt(r.b[0], px0, pz0, py0, 38.f);
        r.carNav[0] = {2, 1, 128.f, 2.05f, 0.f};
        r.car[0].x = cx0; r.car[0].z = cz0; r.car[0].yaw = cy0; r.car[0].v = 12.f; r.car[0].want = 12.f; r.car[0].stop = 0; r.car[0].hurt = 0;
        int nmEv = 0, refillEv = 0;
        for (int i = 0; i < 180; i++) {
            r.events.clear();
            Input in{};
            in.manual = true;
            in.throttle = 1.f;
            r.step(in);
            for (const auto& e : r.events) {
                if (e.kind == NEAR_MISS) nmEv++;
                if (e.kind == NOS_REFILL) refillEv++;
            }
        }
        printf("[6] NEAR MISS count=%d (events=%d), NOS refills=%d, tanks=%d\n",
               r.nearMisses, nmEv, refillEv, r.b[0].tanks);
        CHECK(r.nearMisses >= 1 && nmEv >= 1, "Near-Miss detection did not trigger");
        CHECK(refillEv >= 1 && r.b[0].tanks >= 1, "NOS Style recharge did not refill bottle");

        // Low-speed hard braking pitch check (no unrealistic stoppie near 0 km/h)
        r.place(r.b[0], 450.f, 0.f, 4.0f);
        float maxLowPitch = 0.f;
        for (int i = 0; i < 60; i++) {
            Input in{};
            in.manual = true;
            in.brake = 1.f;
            r.step(in);
            maxLowPitch = std::max(maxLowPitch, fabsf(r.b[0].pitch));
        }
        printf("[6b] Low-speed hard brake max |pitch| = %.4f rad\n", maxLowPitch);
        CHECK(maxLowPitch < 0.12f, "Unrealistic low-speed stoppie pitch: %.3f", maxLowPitch);
    }

    // ---------------------------------------------------------------- 7. Persistent 2000s Underground FM Radio Synthesis
    {
        CHECK(radioList().size() == 7, "expected 7 radio stations (6 FM + Off), got %zu", radioList().size());
        Tune ug = compose("underground");
        CHECK(ug.len() > 48000 * 30 && ug.r.size() == ug.l.size(), "underground song too short (%d samples)", ug.len());
        double sumSq = 0.0;
        bool allFinite = true;
        for (int i = 0; i < ug.len(); i++) {
            float lv = ug.l[size_t(i)], rv = ug.r[size_t(i)];
            if (!std::isfinite(lv) || !std::isfinite(rv)) { allFinite = false; break; }
            sumSq += double(lv) * lv + double(rv) * rv;
        }
        double rms = sqrt(sumSq / std::max(1, ug.len() * 2));
        printf("[7] FM Radio 'underground' (%s, %.0f BPM): %.1f s, RMS=%.4f\n",
               ug.name.c_str(), ug.bpm, ug.len() / 48000.0, rms);
        CHECK(allFinite && rms > 0.05 && rms < 0.95, "underground PCM abnormal (finite=%d rms=%.4f)", allFinite, rms);
    }

    // ---------------------------------------------------------------- 8. Crews & 24 Missions Integrity (incl. Drag 1000m, Place Masséna, Port & Street X / Drift)
    {
        const auto& crews = crewList();
        const auto& missions = missionList();
        CHECK(crews.size() == 4, "expected 4 biker crews, got %zu", crews.size());
        CHECK(missions.size() == 24, "expected 24 missions, got %zu", missions.size());
        int todSeen[TOD_COUNT] = {}, crewSeen[CREW_COUNT] = {}, modeSeen[MODE_COUNT] = {};
        for (const auto& m : missions) {
            CHECK(ids.count(m.trackId) == 1, "mission %s invalid trackId %s", m.id, m.trackId);
            CHECK(m.mode >= 0 && m.mode < MODE_COUNT, "mission %s invalid mode %d", m.id, m.mode);
            CHECK(m.tod >= 0 && m.tod < TOD_COUNT, "mission %s invalid tod %d", m.id, m.tod);
            CHECK(m.crew >= 0 && m.crew < CREW_COUNT, "mission %s invalid crew %d", m.id, m.crew);
            CHECK(m.cash > 0 && m.rep > 0, "mission %s zero reward", m.id);
            todSeen[m.tod]++; crewSeen[m.crew]++; modeSeen[m.mode]++;
        }
        CHECK(todSeen[TOD_NIGHT] > 0 && todSeen[TOD_SUNSET] > 0 && todSeen[TOD_DAY] > 0,
              "missions must cover Night/Sunset/Day (%d/%d/%d)", todSeen[0], todSeen[1], todSeen[2]);
        CHECK(modeSeen[MODE_DRIFT] >= 2, "expected >=2 Drift missions, got %d", modeSeen[MODE_DRIFT]);
        CHECK(modeSeen[MODE_DRAG] >= 2, "expected >=2 Drag 1000m missions, got %d", modeSeen[MODE_DRAG]);
        CHECK(modeSeen[MODE_STUNT] == 1, "expected the stunt show of mission 8, got %d", modeSeen[MODE_STUNT]);
        for (int c = 0; c < CREW_COUNT; c++) CHECK(crewSeen[c] >= 3, "crew %d has too few missions (%d)", c, crewSeen[c]);
        printf("[8] Crews=%zu, Missions=%zu (Night=%d Sunset=%d Day=%d Drift=%d Drag=%d)\n",
               crews.size(), missions.size(), todSeen[0], todSeen[1], todSeen[2], modeSeen[MODE_DRIFT], modeSeen[MODE_DRAG]);
    }

    // ---------------------------------------------------------------- 9. Story Mode, Shops & Pubs, Dual Brakes, Clutch Wheelie & Manual/Auto Gearbox
    {
        // 9a. Widened Azuria Bay + Story starter bike + 7 Story Chapters + 16 City POIs
        CHECK(fabsf(cityNight.def.half - 8.4f) < 0.01f, "Azuria Bay half-width expected 8.4 m, got %.2f", cityNight.def.half);
        CHECK(STARTER_BIKE == 4 && bikePrice(STARTER_BIKE) == 0, "Starter bike must be index 4 (NINETEEN 500) at $0");
        CHECK(bikePrice(0) > 0 && bikePrice(1) > 0 && bikePrice(2) > 0 && bikePrice(3) > 0, "Non-starter bikes must be purchasable");
        CHECK(storyStageOf(0, -1, false, false, false) == 0 &&
              storyStageOf(1, -1, false, false, false) == 1 &&
              storyStageOf(1, CREW_REDLINE, false, false, false) == 2 &&
              storyStageOf(1, CREW_REDLINE, true,  false, false) == 3 &&
              storyStageOf(3, CREW_REDLINE, true,  false, false) == 4 &&
              storyStageOf(6, CREW_REDLINE, true,  true,  false) == 5 &&
              storyStageOf(12, CREW_REDLINE, true, true,  true)  == 6,
              "7-chapter Story stage progression broken");
        const auto& pois = cityPoiList();
        int nShop = 0, nPub = 0, nMis = 0, nGas = 0, nMeet = 0, nHidden = 0, pubMask = 0, shopMask = 0;
        for (const auto& p : pois) {
            CHECK(p.frac >= 0.f && p.frac < 1.f, "POI %s frac out of range %.3f", p.id, p.frac);
            if (p.kind <= POI_SHOP_NEON) { nShop++; shopMask |= (1 << p.param); }
            else if (p.kind == POI_PUB)  { nPub++;  pubMask  |= (1 << p.param); }
            else if (p.kind == POI_MISSION) nMis++;
            else if (p.kind == POI_GAS) nGas++;
            else if (p.kind == POI_MEET) nMeet++;
            if (p.hidden) nHidden++;
        }
        CHECK(pois.size() == 16, "Expected 16 POIs, got %zu", pois.size());
        CHECK(nShop == 5 && shopMask == 0b111, "Expected 5 Shops (3 Azuria + Docks Secret + Bayview Gas), got %d (mask %d)", nShop, shopMask);
        CHECK(nPub == 5 && pubMask == 0b1111, "Expected 5 Pubs (4 City + Bayview Motel/Bar) covering all 4 gangs, got %d (mask %d)", nPub, pubMask);
        CHECK(nMis == 3 && nGas == 2 && nMeet == 1 && nHidden == 2,
              "Expected 3 Mission starts, 2 Gas stations, 1 Port Meet, 2 Hidden Shops, got mis=%d gas=%d meet=%d hidden=%d",
              nMis, nGas, nMeet, nHidden);
        for (int bi = 0; bi < BIKES(); bi++) {
            const float rl = bikeRedline(bi);
            CHECK(rl == engineSpec(bikeList()[bi].engine).redline && rl > 0.f, "bike %d abnormal redline %.0f", bi, rl);
        }

        // 9b. Separated Front Brake vs Rear Brake deceleration
        auto measureStop = [&](bool useFront) {
            Race r; r.mine = STARTER_BIKE; r.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 13, 0.f, 200.f);
            r.place(r.b[0], 200.f, 0.f, 28.f); r.b[0].gear = 3;
            for (int i = 0; i < 90; i++) {
                Input in{}; in.manual = true;
                if (useFront) in.frontBrake = 1.f; else in.rearBrake = 1.f;
                r.step(in);
            }
            return r.b[0].speed;
        };
        const float vAfterFront = measureStop(true);
        const float vAfterRear  = measureStop(false);
        printf("[9b] Braking from 28 m/s (0.75s): front->%.2f m/s, rear->%.2f m/s\n", vAfterFront, vAfterRear);
        CHECK(vAfterFront < vAfterRear && vAfterRear < 26.f, "Front brake must decelerate stronger than rear brake (%.2f vs %.2f)", vAfterFront, vAfterRear);

        // 9c. Clutch-Kick Wheelie + Rear Brake Wheelie Recovery
        {
            Race r; r.mine = 2; r.playerTune = stock;
            r.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 17, 0.f, 220.f);
            r.place(r.b[0], 220.f, 0.f, 9.f); r.b[0].gear = 1;
            // Hold clutch + throttle for half a second to build clutch-kick RPM
            float revDuringClutch = 0.f;
            for (int i = 0; i < 60; i++) {
                Input in{}; in.manual = true; in.throttle = 1.f; in.clutch = 1.f;
                r.step(in);
                revDuringClutch = std::max(revDuringClutch, r.b[0].rpm);
            }
            // Dump clutch while staying on throttle -> wheelie pops up!
            float peakWheelie = 0.f, minPitch = 0.f;
            for (int i = 0; i < 120; i++) {
                Input in{}; in.manual = true; in.throttle = 1.f; in.clutch = 0.f;
                r.step(in);
                peakWheelie = std::max(peakWheelie, r.wheelie);
                minPitch = std::min(minPitch, r.b[0].pitch);
            }
            // Tap rear brake -> brings the front wheel cleanly back down
            for (int i = 0; i < 80; i++) {
                Input in{}; in.manual = true; in.throttle = 0.f; in.rearBrake = 1.f;
                r.step(in);
            }
            printf("[9c] Clutch-Kick Wheelie: clutchRPM=%.2f, peakWheelie=%.2f rad (%.0f deg), afterRearBrake=%.3f rad\n",
                   revDuringClutch, peakWheelie, peakWheelie * 57.2958f, r.wheelie);
            CHECK(revDuringClutch > 0.70f, "Clutch did not free-rev engine (rpm=%.2f)", revDuringClutch);
            CHECK(peakWheelie > 0.14f && minPitch < -0.14f, "Clutch-kick did not pop a wheelie (peak=%.3f pitch=%.3f)", peakWheelie, minPitch);
            CHECK(r.wheelie < 0.08f, "Rear brake did not bring wheelie down (rem=%.3f)", r.wheelie);
        }

        // 9d. Manual vs Automatic Gearbox in Free Ride
        {
            Race rMan; rMan.mine = STARTER_BIKE; rMan.manualGear = true;
            rMan.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 19, 0.f, 250.f);
            rMan.place(rMan.b[0], 250.f, 0.f, 5.f); rMan.b[0].gear = 1;
            for (int i = 0; i < 3 * 120; i++) { Input in{}; in.manual = true; in.throttle = 1.f; rMan.step(in); }
            CHECK(rMan.b[0].gear == 1, "Manual gearbox auto-shifted to gear %d!", rMan.b[0].gear);
            { Input in{}; in.manual = true; in.throttle = 1.f; in.shiftUp = true; rMan.step(in); }
            CHECK(rMan.b[0].gear == 2, "Manual shiftUp failed (gear=%d)", rMan.b[0].gear);
            // Let the shift cut finish before selecting another gear.
            for(int tick=0;tick<15;tick++){ Input in{}; in.manual=true; in.throttle=1.f; rMan.step(in); }
            { Input in{}; in.manual = true; in.throttle = 1.f; in.shiftUp = true; rMan.step(in); }
            CHECK(rMan.b[0].gear == 3, "Manual 2nd shiftUp failed (gear=%d)", rMan.b[0].gear);
            // Let the shift cut finish before selecting another gear.
            for(int tick=0;tick<15;tick++){ Input in{}; in.manual=true; in.throttle=1.f; rMan.step(in); }
            { Input in{}; in.manual = true; in.throttle = 0.f; in.shiftDown = true; rMan.step(in); }
            CHECK(rMan.b[0].gear == 2, "Manual shiftDown failed (gear=%d)", rMan.b[0].gear);

            Race rAuto; rAuto.mine = STARTER_BIKE; rAuto.manualGear = false;
            rAuto.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 19, 0.f, 250.f);
            rAuto.place(rAuto.b[0], 250.f, 0.f, 5.f); rAuto.b[0].gear = 1;
            for (int i = 0; i < 4 * 120; i++) { Input in{}; in.manual = true; in.throttle = 1.f; rAuto.step(in); }
            printf("[9d] Gearbox check: manual held G1 then shifted 1->2->3->2; auto reached G%d\n", rAuto.b[0].gear);
            CHECK(rAuto.b[0].gear >= 2, "Automatic gearbox failed to upshift (gear=%d)", rAuto.b[0].gear);
        }
    }

    // ---------------------------------------------------------------- 10. Open-World Azuria Bay + Place Masséna + Autoroute A8 + Basse Corniche + Bayview Village
    {
        const CityGrid& G = cityGrid();
        // 10a. All intersections (Azuria Bay + Drag 1000m + A8 + Docks + Mont Boron + Bayview Village) & Place Masséna plaza must be 100% drivable asphalt; Colline du Château headland elevated & solid!
        CHECK(G.nodes.size() >= 49 && G.edges.size() >= 60 && G.hwyEdgeIdx >= 0 && G.dragEdgeIdx >= 0 && G.a8Edges.size() == 5,
              "Unexpected Azuria Bay+A8+Drag+Village road graph (%zu nodes, %zu edges, hwy=%d, drag=%d, a8=%zu)",
              G.nodes.size(), G.edges.size(), G.hwyEdgeIdx, G.dragEdgeIdx, G.a8Edges.size());
        for (size_t ni = 0; ni < G.nodes.size(); ni++) {
            float ix = G.nodes[ni].x, iz = G.nodes[ni].z;
            float2 bn; float pen = 0.f;
            CHECK(!G.collide(ix, iz, 0.65f, bn, pen), "Road node %zu (%.0f,%.0f) falsely collided!", ni, ix, iz);
            CHECK(G.distFromAsphalt(ix, iz) <= 0.f, "Road node %zu not asphalt (fa=%.2f)", ni, G.distFromAsphalt(ix, iz));
        }
        {
            float mx = CityGrid::MASSENA_X, mz = CityGrid::MASSENA_Z; float2 bn; float pen = 0.f;
            CHECK(!G.collide(mx, mz, 0.65f, bn, pen) && G.distFromAsphalt(mx, mz) <= 0.f, "Place Masséna plaza must be open & drivable!");
            CHECK(std::string(G.districtName(mx, mz)) == "PLACE MASSÉNA", "Place Masséna district mismatch");
        }
        {
            float cx = CityGrid::CHATEAU_X, cz = CityGrid::CHATEAU_Z; float2 bn; float pen = 0.f;
            CHECK(G.elevation(cx, cz) > 38.f, "Colline du Château headland too low (%.1f m)", G.elevation(cx, cz));
            CHECK(G.collide(cx, cz, 0.65f, bn, pen), "Colline du Château peak should collide");
            CHECK(G.elevation(0.f, G.shoreZ(0.f) - 45.f) < 0.f, "Baie d'Azuria sea should be below water level");
        }

        // 10b. Unified curved polyline road mesh + Place Masséna checkerboard + A8 + Drag 1000m + Basse Corniche + Bayview Village
        std::vector<Vtx> gv; std::vector<uint32_t> gix; std::vector<GridRoadChunk> chunks;
        buildCityRoadMesh(cityGrid(), cityNight.def.half, gv, gix, chunks);
        CHECK(chunks.size() >= 70 && !gv.empty() && !gix.empty(), "Expected >=70 open-world road chunks, got %zu", chunks.size());
        bool meshFinite = true;
        for (size_t i = 0; i < gv.size(); i += 17)
            if (!std::isfinite(gv[i].p.x) || !std::isfinite(gv[i].p.y) || !std::isfinite(gv[i].p.z)) meshFinite = false;
        CHECK(meshFinite, "Open-world road mesh contains non-finite vertex");

        // 10b2. All 9 Bayview Village intersections & Basse Corniche / Route 99 centerline must be open asphalt; all 4 village blocks solid!
        for (int r = 0; r < CityGrid::VZ; r++) for (int c = 0; c < CityGrid::VX; c++) {
            float ix = G.vxAt[c], iz = G.vzAt[r];
            float2 bn; float pen = 0.f;
            CHECK(!G.collide(ix, iz, 0.65f, bn, pen), "Village intersection (%d,%d) falsely collided!", c, r);
            CHECK(G.distFromAsphalt(ix, iz) <= 0.f, "Village intersection (%d,%d) not asphalt", c, r);
        }
        const auto& hwy = G.edges[size_t(G.hwyEdgeIdx)];
        for (float hs = 0.f; hs <= hwy.len; hs += 60.f) {
            float tx, tz, ty; G.edgePose(G.hwyEdgeIdx, hs, 1, 0.f, tx, tz, ty);
            float2 bn; float pen = 0.f;
            CHECK(!G.collide(tx, tz, 0.65f, bn, pen), "Basse Corniche / Route 99 blocked at s=%.0f!", hs);
            CHECK(G.distFromAsphalt(tx, tz) <= 0.f, "Basse Corniche / Route 99 not asphalt at s=%.0f", hs);
        }
        int solidVilBlocks = 0;
        for (int r = 0; r < CityGrid::VZ - 1; r++) for (int c = 0; c < CityGrid::VX - 1; c++) {
            float x0, x1, z0, z1; G.villageBlockBounds(c, r, x0, x1, z0, z1, 0.f);
            float mx = (x0 + x1) * .5f, mz = (z0 + z1) * .5f;
            float2 bn; float pen = 0.f;
            if (G.collide(mx, mz, 0.65f, bn, pen) && pen > 10.f) solidVilBlocks++;
        }
        CHECK(solidVilBlocks == 4, "Expected 4 solid Bayview Village blocks, got %d", solidVilBlocks);

        // 10c. All 16 POIs (Azuria Bay Shops, Pubs, Gas Stations, Port Meet & Bayview Village) sit on valid drivable streets & outside buildings
        for (const auto& p : cityPoiList()) {
            float tx = p.wx, tz = p.wz; float2 bn; float pen = 0.f;
            CHECK(G.distFromAsphalt(p.wx, p.wz) < 8.5f, "POI %s too far from street (%.2f)", p.name, G.distFromAsphalt(p.wx, p.wz));
            CHECK(!G.collide(tx, tz, 0.2f, bn, pen), "POI %s collides with building!", p.name);
        }

        // 10d. Dijkstra 2D GPS routing: Promenade -> Jean-Médecin, Promenade -> Cimiez, AND Promenade -> Bayview Village!
        const auto& PL = cityPoiList();
        float sx, sz, sy; G.edgePose(2, 160.f, 1, 0.f, sx, sz, sy);
        auto rJeanMed  = G.route(sx, sz, sy, PL[1].wx, PL[1].wz);
        auto rCimiez   = G.route(sx, sz, sy, PL[2].wx, PL[2].wz);
        auto rVillage  = G.route(sx, sz, sy, PL[14].wx, PL[14].wz);
        printf("[10d] 2D GPS Promenade->Jean-Médecin: %.0f m (%zu pts) cue='%s'\n",
               rJeanMed.distance, rJeanMed.pts.size(), rJeanMed.nextCue.c_str());
        printf("[10d] 2D GPS Promenade->Cimiez: %.0f m (%zu pts) cue='%s'\n",
               rCimiez.distance, rCimiez.pts.size(), rCimiez.nextCue.c_str());
        printf("[10d] 2D GPS Promenade->BayviewVillage Gas: %.0f m (%zu pts) cue='%s'\n",
               rVillage.distance, rVillage.pts.size(), rVillage.nextCue.c_str());
        CHECK(rJeanMed.pts.size() >= 3 && rJeanMed.distance > 400.f && rJeanMed.distance < 1100.f && !rJeanMed.nextCue.empty(),
              "Dijkstra GPS Promenade->Jean-Médecin invalid (dist=%.0f pts=%zu)", rJeanMed.distance, rJeanMed.pts.size());
        CHECK(rCimiez.pts.size() >= 4 && rCimiez.distance > 900.f && rCimiez.distance < 1700.f && !rCimiez.nextCue.empty(),
              "Dijkstra GPS Promenade->Cimiez invalid (dist=%.0f pts=%zu)", rCimiez.distance, rCimiez.pts.size());
        CHECK(rVillage.pts.size() >= 6 && rVillage.distance > 2200.f && rVillage.distance < 3400.f && !rVillage.nextCue.empty(),
              "Dijkstra GPS Azuria->BayviewVillage invalid (dist=%.0f pts=%zu)", rVillage.distance, rVillage.pts.size());

        // 10e. TRUE 360-DEGREE OPEN-WORLD RIDE: Leave Place Masséna, ride North up angled Avenue Jean-Médecin with ZERO resets!
        Race r;
        r.mine = STARTER_BIKE;
        r.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 42, 0.f, 0.f);
        const float2 pA = simd_make_float2(120.f, -305.f), pB = simd_make_float2(0.f, 175.f);
        const float2 jmDir = simd_normalize(pB - pA);
        const float jmYaw = atan2f(jmDir.x, jmDir.y);
        r.placeAt(r.b[0], pA.x + jmDir.x * 20.f, pA.y + jmDir.y * 20.f, jmYaw, 18.f);
        r.b[0].gear = 2;
        int resets = 0;
        float maxZ = -305.f, maxOff = 0.f;
        for (int i = 0; i < 24 * 120; i++) {
            r.events.clear();
            Input in{};
            in.manual = true;
            in.throttle = 0.85f;
            // Lateral error from Avenue Jean-Médecin centerline
            float2 rel = simd_make_float2(r.b[0].x, r.b[0].z) - pA;
            float2 rt = simd_make_float2(jmDir.y, -jmDir.x);
            float lat = simd_dot(rel, rt);
            float wantYaw = jmYaw - std::clamp(lat * 0.04f, -0.25f, 0.25f);
            in.steer = std::clamp(remainderf(wantYaw - r.b[0].yaw, 6.2831853f) * 2.5f, -0.6f, 0.6f);
            r.step(in);
            for (const auto& e : r.events) if (e.kind == RESET && e.rider == 0) resets++;
            maxZ = std::max(maxZ, r.b[0].z);
            maxOff = std::max(maxOff, r.b[0].off);
            if (r.b[0].z > 140.f) break;
        }
        std::string arrivedDist = G.districtName(r.b[0].x, r.b[0].z);
        printf("[10e] Open-World Nice Ride (Av. Jean-Médecin): x=%.1f z=%.1f district='%s' resets=%d maxOff=%.3f\n",
               r.b[0].x, r.b[0].z, arrivedDist.c_str(), resets, maxOff);
        CHECK(resets == 0, "Open-world Nice ride triggered %d unwanted circuit resets!", resets);
        CHECK(maxZ > 130.f, "Bike failed to ride up Avenue Jean-Médecin (maxZ=%.1f)", maxZ);
        CHECK(maxOff < 0.15f, "Avenue Jean-Médecin should be pure asphalt (maxOff=%.3f)", maxOff);
        CHECK(arrivedDist == "JEAN-MÉDECIN · CARRÉ D'OR", "Expected JEAN-MÉDECIN · CARRÉ D'OR, got '%s'", arrivedDist.c_str());

        // 10f. SEAMLESS NICE PORT -> BASSE CORNICHE / ROUTE 99 -> BAYVIEW VILLAGE RIDE (zero barriers, zero resets!)
        Race rv;
        rv.mine = 0;
        rv.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 77, 0.f, 0.f);
        float hx0, hz0, hy0; G.edgePose(G.hwyEdgeIdx, 15.f, 1, 0.f, hx0, hz0, hy0);
        rv.placeAt(rv.b[0], hx0, hz0, hy0, 24.f);
        rv.b[0].gear = 3;
        int vResets = 0; bool sawHighway = false;
        for (int i = 0; i < 48 * 120; i++) {
            rv.events.clear();
            Input in{}; in.manual = true; in.throttle = 0.80f;
            float aimX = std::min(rv.b[0].x + 36.f, 2340.f);
            float aimZ = -480.f;
            if (aimX < CityGrid::HWY_X1) {
                float u = std::clamp((aimX - CityGrid::HWY_X0) / (CityGrid::HWY_X1 - CityGrid::HWY_X0), 0.f, 1.f);
                float tx, tz, ty; G.edgePose(G.hwyEdgeIdx, u * hwy.len, 1, 0.f, tx, tz, ty);
                aimX = tx; aimZ = tz;
            }
            float wantYaw = atan2f(aimX - rv.b[0].x, aimZ - rv.b[0].z);
            in.steer = std::clamp(remainderf(wantYaw - rv.b[0].yaw, 6.2831853f) * 2.2f, -0.55f, 0.55f);
            rv.step(in);
            for (const auto& e : rv.events) if (e.kind == RESET && e.rider == 0) vResets++;
            if (G.districtId(rv.b[0].x, rv.b[0].z) == 6) sawHighway = true;
            if (rv.b[0].x > 2260.f) break;
        }
        std::string vilDist = G.districtName(rv.b[0].x, rv.b[0].z);
        printf("[10f] Nice->BasseCorniche->Village Ride: x=%.1f z=%.1f district='%s' sawHwy=%d resets=%d\n",
               rv.b[0].x, rv.b[0].z, vilDist.c_str(), sawHighway ? 1 : 0, vResets);
        CHECK(vResets == 0 && sawHighway && vilDist == "BAYVIEW VILLAGE" && rv.b[0].x > 2240.f,
              "Failed seamless Nice->BasseCorniche->Bayview Village ride (x=%.1f dist='%s' sawHwy=%d resets=%d)",
              rv.b[0].x, vilDist.c_str(), sawHighway ? 1 : 0, vResets);
    }

    // ---------------------------------------------------------------- 11. Controllable Motorcycle Corner-Exit Power-Slide & Rear-Brake Slide Physics (Easy to ride, zero falls!)
    {
        const CityGrid& G11 = cityGrid();
        Race rd;
        rd.mine = 0;
        rd.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 101, 0.f, 0.f);
        float sx, sz, sy; G11.edgePose(2, 120.f, 1, 0.f, sx, sz, sy);
        rd.placeAt(rd.b[0], sx, sz, sy, 26.f);
        rd.b[0].gear = 2;
        // 11a. Corner exit: lean right + pin full throttle early -> the rear moves a little, and never throws the rider
        float maxPowerSlide = 0.f, maxPowerDrift = 0.f;
        for (int i = 0; i < 180; i++) {
            Input in{}; in.manual = true; in.throttle = 1.f; in.steer = 0.75f;
            rd.step(in);
            maxPowerSlide = std::max(maxPowerSlide, rd.powerSlide);
            maxPowerDrift = std::max(maxPowerDrift, fabsf(rd.driftAngle));
        }
        CHECK(rd.b[0].falls == 0 && rd.b[0].state == RIDING, "Corner-exit power-slide caused an unfair fall!");
        // On the street the tail only moves a few degrees; the full slide belongs to the drift contests (ride_test, gripTest).
        CHECK(maxPowerSlide > 0.10f && maxPowerDrift > 0.02f && maxPowerDrift < 0.11f,
              "Power-slide out of expected controllable window (slide=%.2f drift=%.3f rad)", maxPowerSlide, maxPowerDrift);

        // 11b. Rear-brake slide: heavy rear brake while turning -> smooth controllable tail slide & clean recovery on release
        G11.edgePose(3, 80.f, 1, 0.f, sx, sz, sy);
        rd.placeAt(rd.b[0], sx, sz, sy, 32.f);
        rd.b[0].gear = 3; rd.driftAngle = 0.f; rd.powerSlide = 0.f; rd.rearSlide = 0.f;
        float maxRearSlide = 0.f, maxRearDrift = 0.f;
        for (int i = 0; i < 120; i++) {
            Input in{}; in.manual = true; in.rearBrake = 1.f; in.steer = 0.65f;
            rd.step(in);
            maxRearSlide = std::max(maxRearSlide, rd.rearSlide);
            maxRearDrift = std::max(maxRearDrift, fabsf(rd.driftAngle));
        }
        // Release rear brake and straighten: drift must self-center smoothly!
        for (int i = 0; i < 90; i++) {
            Input in{}; in.manual = true; in.throttle = 0.3f; in.steer = 0.f;
            rd.step(in);
        }
        printf("[11] Motorcycle Slide Physics: powerSlide=%.2f (%.1f deg) | rearSlide=%.2f (%.1f deg) | recoveredDrift=%.2f deg | falls=%d\n",
               maxPowerSlide, maxPowerDrift * 57.2958f, maxRearSlide, maxRearDrift * 57.2958f, fabsf(rd.driftAngle) * 57.2958f, rd.b[0].falls);
        CHECK(rd.b[0].falls == 0 && rd.b[0].state == RIDING, "Rear-brake slide caused an unfair fall!");
        CHECK(maxRearSlide > 0.45f && maxRearDrift > 0.08f && maxRearDrift < 0.32f,
              "Rear-brake slide out of expected controllable window (slide=%.2f drift=%.3f rad)", maxRearSlide, maxRearDrift);
        CHECK(fabsf(rd.driftAngle) < 0.03f, "Drift angle failed to self-center cleanly after releasing rear brake (%.3f)", rd.driftAngle);
    }

    // ---------------------------------------------------------------- 12. v3.0.0 GDD 5-Phase Verification (Stunts/Backfire, Hip-Hop/Tunnel, Dyno/Stars, Drift Mode, Docks/Mont Boron/Preset)
    {
        // 12a. Phase 1: Stoppie endo under heavy front brake at speed + Pops & Bangs BACKFIRE + fast arcade crash respawn (<1.3s)
        {
            Race r; r.mine = 2; r.playerTune = maxed;
            r.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 201, 0.f, 220.f);
            r.place(r.b[0], 220.f, 0.f, 24.f); r.b[0].gear = 3;
            float peakStoppie = 0.f;
            for (int i = 0; i < 80; i++) {
                Input in{}; in.manual = true; in.frontBrake = 1.f; in.weight = 1.f;          // the long cruiser needs his weight over the bars
                r.step(in);
                peakStoppie = std::max(peakStoppie, r.stoppie);
            }
            CHECK(peakStoppie > 0.08f, "Stoppie failed to lift rear under hard front brake (peak=%.3f)", peakStoppie);

            // Pops & Bangs: rev high then chop throttle -> BACKFIRE event triggers
            r.place(r.b[0], 240.f, 0.f, 34.f); r.b[0].gear = 2;
            for (int i = 0; i < 40; i++) { Input in{}; in.manual = true; in.throttle = 1.f; r.step(in); }
            int backfires = 0;
            for (int i = 0; i < 80; i++) {
                r.events.clear();
                Input in{}; in.manual = true; in.throttle = 0.f;
                r.step(in);
                for (const auto& e : r.events) if (e.kind == BACKFIRE && e.rider == 0) backfires++;
            }
            CHECK(backfires >= 1, "Pops & Bangs BACKFIRE did not fire on off-throttle decel");

            // Fast arcade respawn: trigger crash and ensure rider is back on bike within <= 1.30 s (156 ticks)
            r.fall(0, 1, v3(0,0,0));
            int respawnTicks = 0;
            for (int i = 0; i < 180; i++) {
                Input in{}; in.manual = true;
                r.step(in);
                respawnTicks = i + 1;
                if (r.b[0].state == RIDING) break;
            }
            printf("[12a] Phase 1: peakStoppie=%.2f rad (%.0f deg), backfires=%d, crashRespawn=%.2f s\n",
                   peakStoppie, peakStoppie * 57.2958f, backfires, respawnTicks / 120.f);
            CHECK(r.b[0].state == RIDING && respawnTicks <= 156,
                  "Arcade respawn too slow (state=%d ticks=%d / %.2f s)", r.b[0].state, respawnTicks, respawnTicks / 120.f);
        }

        // 12b. Phase 2: 94 BPM Hip-Hop Underground FM station + Tunnel de la Corniche acoustics zone
        {
            Tune hh = compose("hiphop");
            CHECK(hh.len() > 48000 * 25 && hh.bpm >= 90.f && hh.bpm <= 100.f, "hiphop track abnormal (len=%d bpm=%.1f)", hh.len(), hh.bpm);
            double s2 = 0.0; bool fin = true;
            for (int i = 0; i < hh.len(); i++) {
                if (!std::isfinite(hh.l[size_t(i)]) || !std::isfinite(hh.r[size_t(i)])) { fin = false; break; }
                s2 += double(hh.l[size_t(i)]) * hh.l[size_t(i)] + double(hh.r[size_t(i)]) * hh.r[size_t(i)];
            }
            double rms = sqrt(s2 / std::max(1, hh.len() * 2));
            const CityGrid& G = cityGrid();
            const bool inTun = G.inTunnel(1550.f, -460.f);
            const bool outTun = G.inTunnel(120.f, -305.f);
            printf("[12b] Phase 2: Hip-Hop '%s' (%.0f BPM, RMS=%.4f), inTunnel(Corniche)=%d, inTunnel(Massena)=%d\n",
                   hh.name.c_str(), hh.bpm, rms, int(inTun), int(outTun));
            CHECK(fin && rms > 0.05 && rms < 0.95, "hiphop PCM abnormal (fin=%d rms=%.4f)", fin, rms);
            CHECK(inTun && !outTun, "Tunnel de la Corniche detection broken (in=%d out=%d)", int(inTun), int(outTun));
        }

        // 12c. Phase 3: Dyno Gear Ratio / Suspension / Drag Swingarm + Star Rating + Magazine Covers
        {
            Tuning tShort = maxed; tShort.gearRatio = -1.f; tShort.suspStiff = 1.f; tShort.swingarm = 1;
            Tuning tTall  = maxed; tTall.gearRatio  =  1.f; tTall.suspStiff  = -1.f; tTall.swingarm = 0;
            BikeSpec bShort = tunedBike(0, tShort, CREW_APEX);
            BikeSpec bTall  = tunedBike(0, tTall,  CREW_APEX);
            CHECK(bTall.top() > bShort.top() + 2.f, "Dyno tall gearRatio did not raise top speed (%.1f vs %.1f)", bTall.top(), bShort.top());
            CHECK(bShort.pull > bTall.pull + 0.5f, "Dyno short gearRatio did not raise acceleration pull (%.2f vs %.2f)", bShort.pull, bTall.pull);

            Tuning tFull = maxed;
            tFull.finish = 3; tFull.vinyl = 2; tFull.vinylCol = 2; tFull.rimCol = 2; tFull.swingarm = 1; tFull.neon = 2; tFull.flame = 2; tFull.neonMode = 2; tFull.rimNeon = 1;
            float sStock = starRatingOf(stock, 0);
            float sFull  = starRatingOf(tFull, 3);
            printf("[12c] Phase 3: Dyno short=%.1f km/h (pull %.2f) vs tall=%.1f km/h | Stars: stock=%.1f★ -> full=%.1f★ (tier %d★)\n",
                   bShort.top() * 3.6f, bShort.pull, bTall.top() * 3.6f, sStock, sFull, starTierOf(sFull));
            CHECK(sStock <= 1.0f && sFull >= 4.5f && starTierOf(sFull) == 5,
                  "Visual Star Rating scaling broken (stock=%.2f full=%.2f)", sStock, sFull);
            CHECK(magCovers().size() == 4, "Expected 4 Magazine Covers (2★..5★), got %zu", magCovers().size());
        }

        // 12d. Phase 4: Street X / Drift mode scoring, multiplier & crash unbanked-chain loss
        {
            Race rd; rd.mine = 1; rd.playerTune = maxed;
            rd.startMode(cityNight, MODE_DRIFT, 1, 0.f, 0, 303, 5000.f, 120.f);
            CHECK(rd.mode == MODE_DRIFT && rd.driftTarget >= 5000.f, "MODE_DRIFT init failed");
            rd.place(rd.b[0], 140.f, 0.f, 30.f); rd.b[0].gear = 3;
            for (int i = 0; i < 120; i++) {
                Input in{}; in.manual = true; in.throttle = 1.f; in.rearBrake = 0.65f; in.steer = 0.85f;
                rd.step(in);
            }
            const float chainBuilt = rd.driftChain;
            CHECK(chainBuilt > 50.f, "MODE_DRIFT failed to build live driftChain (%.1f)", chainBuilt);
            // Crash must wipe unbanked chain!
            rd.fall(0, 1, v3(0,0,0));
            CHECK(rd.driftChain == 0.f, "Crash failed to wipe unbanked driftChain (%.1f)", rd.driftChain);
            // Build chain again and straighten to bank it into driftScore
            rd.place(rd.b[0], 180.f, 0.f, 30.f); rd.b[0].state = RIDING; rd.b[0].gear = 3; rd.wallScrapeT = 0.f; // the first run may end against the barrier
            for (int i = 0; i < 110; i++) { Input in{}; in.manual = true; in.throttle = 1.f; in.rearBrake = 0.65f; in.steer = 0.85f; rd.step(in); }
            for (int i = 0; i < 260; i++) { Input in{}; in.manual = true; in.throttle = 0.6f; in.steer = 0.f; rd.step(in); }
            printf("[12d] Phase 4: MODE_DRIFT chainBuilt=%.0f, bankedScore=%.0f\n", chainBuilt, rd.driftScore);
            CHECK(rd.driftScore > 50.f, "MODE_DRIFT failed to bank driftChain into driftScore (%.1f)", rd.driftScore);
        }

        // 12e. Phase 5: Docks du Port + Mont Boron switchbacks + Dijkstra GPS + Rainy Neon Night preset
        {
            const CityGrid& G = cityGrid();
            CHECK(G.districtId(1250.f, -200.f) == 8, "Expected district 8 (Docks), got %d", G.districtId(1250.f, -200.f));
            CHECK(G.districtId(1250.f,  180.f) == 9, "Expected district 9 (Mont Boron), got %d", G.districtId(1250.f, 180.f));
            auto rDocks = G.route(120.f, -305.f, 0.f, 1335.f, -200.f);
            auto rBoron = G.route(120.f, -305.f, 0.f, 1360.f,  155.f);
            printf("[12e] Phase 5: GPS Massena->Docks=%.0f m (%zu pts) | Massena->MontBoron=%.0f m (%zu pts) | Preset='%s'\n",
                   rDocks.distance, rDocks.pts.size(), rBoron.distance, rBoron.pts.size(), cycleModeName(2));
            CHECK(rDocks.pts.size() >= 4 && rDocks.distance > 900.f && rDocks.distance < 2200.f,
                  "Dijkstra GPS to Docks invalid (dist=%.0f pts=%zu)", rDocks.distance, rDocks.pts.size());
            CHECK(rBoron.pts.size() >= 5 && rBoron.distance > 1100.f && rBoron.distance < 2600.f,
                  "Dijkstra GPS to Mont Boron invalid (dist=%.0f pts=%zu)", rBoron.distance, rBoron.pts.size());
            CHECK(std::string(cycleModeName(2)) == "NUIT NÉON PLUVIEUSE", "cycleModeName(2) mismatch");
        }
    }

    // ---------------------------------------------------------------- 13. v3.1.0 Realistic 4-Step Clutch-Drop Burnout, Tire Temp, Dyno Boost Map & Anti-Lag
    {
        // 13a. Realistic 4-step burnout: Front Brake + Clutch + Throttle -> Release Clutch -> Gradual Burnout -> Release Front Brake = Launch!
        Race rb; rb.mine = 0; rb.playerTune = maxed;
        rb.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 404, 0.f, 220.f);
        rb.place(rb.b[0], 220.f, 0.f, 0.f); rb.b[0].gear = 1;
        // Without staging clutch first, front brake + throttle does NOT jump into burnout
        for (int i = 0; i < 30; i++) { Input in{}; in.manual = true; in.frontBrake = 1.f; in.throttle = 1.f; rb.step(in); }
        CHECK(rb.burnout < 0.01f, "Burnout started without clutch staging (burnout=%.3f)", rb.burnout);

        // Step 1-2: Hold Front Brake + Clutch + Throttle for 0.4s -> stages cleanly (engine revs, bike stays still)
        for (int i = 0; i < 48; i++) { Input in{}; in.manual = true; in.frontBrake = 1.f; in.clutch = 1.f; in.throttle = 1.f; rb.step(in); }
        CHECK(rb.burnArm > 0.50f && rb.b[0].rpm > 0.70f && fabsf(rb.b[0].speed) < 0.3f && rb.burnout < 0.01f,
              "Burnout staging failed (arm=%.2f rpm=%.2f v=%.2f burn=%.2f)", rb.burnArm, rb.b[0].rpm, rb.b[0].speed, rb.burnout);

        // Step 3: Release Clutch while holding Front Brake + Throttle -> burnout starts GENTLY then ramps up & warms rear tire!
        for (int i = 0; i < 30; i++) { Input in{}; in.manual = true; in.frontBrake = 1.f; in.clutch = 0.f; in.throttle = 1.f; rb.step(in); }
        const float burnEarly = rb.burnout;
        for (int i = 0; i < 210; i++) { Input in{}; in.manual = true; in.frontBrake = 1.f; in.clutch = 0.f; in.throttle = 1.f; rb.step(in); }
        const float burnPeak = rb.burnout, hotTemp = rb.tireTemp, heldSpd = fabsf(rb.b[0].speed);

        // Step 4: Release Front Brake while staying on Throttle -> the tyre spins on and pushes the bike away, then grips again
        for (int i = 0; i < 60; i++) { Input in{}; in.manual = true; in.frontBrake = 0.f; in.throttle = 1.f; rb.step(in); }
        CHECK(rb.burnout > 0.25f && rb.b[0].speed > 1.0f, "Burnout stopped dead on releasing front brake (burn=%.2f v=%.2f)", rb.burnout, rb.b[0].speed);
        for (int i = 0; i < 60; i++) { Input in{}; in.manual = true; in.frontBrake = 0.f; in.throttle = 1.f; rb.step(in); }
        printf("[13a] Clutch-Drop Burnout: early=%.2f -> peak=%.2f (heldV=%.2f m/s), tireTemp=%.1f C, launchV=%.1f m/s\n",
               burnEarly, burnPeak, heldSpd, hotTemp, rb.b[0].speed);
        CHECK(burnEarly > 0.08f && burnEarly < 0.55f, "Burnout did not start gently (early=%.3f)", burnEarly);
        CHECK(burnPeak > 0.65f && heldSpd < 0.5f && hotTemp > 75.f, "Burnout failed to ramp up & heat tire (peak=%.2f v=%.2f temp=%.1f)", burnPeak, heldSpd, hotTemp);
        CHECK(rb.b[0].speed > 4.0f, "Burnout launch failed on releasing front brake (v=%.2f)", rb.b[0].speed);

        // 13b. Dyno Boost Map & Anti-Lag Exhaust Mode
        Tuning tEco = maxed; tEco.boostMap = 0; tEco.exhaustMode = 0;
        Tuning tAls = maxed; tAls.boostMap = 2; tAls.exhaustMode = 2;
        BikeSpec bEco = tunedBike(0, tEco, CREW_APEX);
        BikeSpec bAls = tunedBike(0, tAls, CREW_APEX);
        CHECK(bAls.top() > bEco.top() + 2.5f && bEco.pull > bAls.pull,
              "Boost Map Eco vs Race scaling broken (eco=%.1f/%.2f vs race=%.1f/%.2f)", bEco.top()*3.6f, bEco.pull, bAls.top()*3.6f, bAls.pull);

        auto countPops = [&](const Tuning& tu, float& peakFlash, float& peakAls) {
            Race rx; rx.mine = 1; rx.playerTune = tu;
            rx.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 405, 0.f, 240.f);
            rx.place(rx.b[0], 240.f, 0.f, 38.f); rx.b[0].gear = 2;
            for (int i = 0; i < 36; i++) { Input in{}; in.manual = true; in.throttle = 1.f; rx.step(in); }
            int pops = 0; peakFlash = 0.f; peakAls = 0.f;
            for (int i = 0; i < 180; i++) {
                rx.events.clear();
                Input in{}; in.manual = true; in.throttle = 0.f;
                rx.step(in);
                for (const auto& e : rx.events) if (e.kind == BACKFIRE && e.rider == 0) pops++;
                peakFlash = std::max(peakFlash, rx.popFlash);
                peakAls = std::max(peakAls, rx.alsBoost);
            }
            return pops;
        };
        float flStock = 0.f, alsStock = 0.f, flAls = 0.f, alsActive = 0.f;
        int popsStock = countPops(tEco, flStock, alsStock);
        int popsAls   = countPops(tAls, flAls, alsActive);
        printf("[13b] Dyno Boost/Exhaust: Eco=%.1f km/h vs Race=%.1f km/h | Pops Stock=%d vs Anti-Lag=%d (flash=%.2f als=%.2f)\n",
               bEco.top()*3.6f, bAls.top()*3.6f, popsStock, popsAls, flAls, alsActive);
        CHECK(popsAls > popsStock && popsAls >= 3 && flAls > 1.0f && alsActive > 0.2f,
              "Anti-Lag exhaust bursts failed (stock=%d als=%d flash=%.2f alsBoost=%.2f)", popsStock, popsAls, flAls, alsActive);
    }

    // ---------------------------------------------------------------- 14. v4.0.0 AZURIA BAY: Autoroute Nord A8, 1000m Straight Drag Strip, Fuel System & Port Bike Meet
    {
        const CityGrid& G = cityGrid();
        CHECK(tracks[0].name == "RIVIERA CLASSIC", "Expected track 0 named RIVIERA CLASSIC, got '%s'", tracks[0].name.c_str());

        // 14a. Autoroute Nord A8 (5 edges, Tunnel A8, smooth roadbed, district 10, direct link into Bayview Village)
        float a8TotalLen = 0.f, a8MaxSlope = 0.f;
        for (int ei : G.a8Edges) {
            const auto& e = G.edges[size_t(ei)];
            CHECK(e.zone == 3, "A8 edge %d should have zone==3, got %d", ei, e.zone);
            a8TotalLen += e.len;
            float prevY = 0.f; bool hasPrev = false;
            for (float s = 0.f; s <= e.len; s += 40.f) {
                float tx, tz, ty; G.edgePose(ei, s, 1, 0.f, tx, tz, ty);
                float2 bn; float pen = 0.f;
                CHECK(!G.collide(tx, tz, 0.65f, bn, pen), "Autoroute A8 edge %d blocked at s=%.0f (%.0f,%.0f)!", ei, s, tx, tz);
                CHECK(G.distFromAsphalt(tx, tz) <= 0.f, "Autoroute A8 edge %d not asphalt at s=%.0f", ei, s);
                float y = G.elevation(tx, tz);
                if (hasPrev) a8MaxSlope = std::max(a8MaxSlope, fabsf(y - prevY) / 40.f);
                prevY = y; hasPrev = true;
            }
        }
        const bool inA8Tun = G.inTunnel(1750.f, 385.f);
        CHECK(inA8Tun, "Tunnel Autoroute A8 detection failed at (1750, 385)");
        CHECK(G.districtId(1420.f, 520.f) == 10 && std::string(G.districtName(1420.f, 520.f)) == "AUTOROUTE NORD · A8",
              "Autoroute Nord A8 district mismatch (%d / '%s')", G.districtId(1420.f, 520.f), G.districtName(1420.f, 520.f));
        auto rA8 = G.route(235.f, 640.f, 1.57f, 2460.f, 0.f);
        printf("[14a] Autoroute Nord A8: totalLen=%.0f m, maxSlope=%.3f, TunnelA8=%d, GPS A8->Village=%.0f m (%zu pts)\n",
               a8TotalLen, a8MaxSlope, int(inA8Tun), rA8.distance, rA8.pts.size());
        CHECK(a8TotalLen > 3200.f && a8MaxSlope < 0.14f, "A8 motorway geometry abnormal (len=%.0f maxSlope=%.3f)", a8TotalLen, a8MaxSlope);
        CHECK(rA8.pts.size() >= 4 && rA8.distance > 2100.f && rA8.distance < 2700.f,
              "Dijkstra GPS over Autoroute A8->Bayview Village invalid (dist=%.0f pts=%zu)", rA8.distance, rA8.pts.size());

        // 14b. Dedicated 1000 m Straight Drag Strip (DRAG_X0 -> DRAG_X1, Z = 405) + openDrag() Physics
        const auto& de = G.edges[size_t(G.dragEdgeIdx)];
        CHECK(fabsf(de.len - 1000.f) < 1.5f, "Drag strip expected exact 1000 m, got %.2f m", de.len);
        CHECK(G.districtId(-710.f, CityGrid::DRAG_Z) == 11 &&
              std::string(G.districtName(-710.f, CityGrid::DRAG_Z)) == "LIGNE DROITE · DRAG 1000M",
              "Drag 1000m district mismatch (%d / '%s')",
              G.districtId(-710.f, CityGrid::DRAG_Z), G.districtName(-710.f, CityGrid::DRAG_Z));
        float dragMaxDY = 0.f;
        float dragY0 = G.elevation(CityGrid::DRAG_X0 + 20.f, CityGrid::DRAG_Z);
        for (float x = CityGrid::DRAG_X0 + 20.f; x <= CityGrid::DRAG_X1 - 20.f; x += 25.f) {
            float tx = x, tz = CityGrid::DRAG_Z;
            float2 bn; float pen = 0.f;
            CHECK(!G.collide(tx, tz, 0.65f, bn, pen), "Drag 1000m strip blocked at x=%.0f!", x);
            dragMaxDY = std::max(dragMaxDY, fabsf(G.elevation(x, CityGrid::DRAG_Z) - dragY0));
        }
        Race rDrag;
        rDrag.mine = 1;
        rDrag.playerTune = maxed;
        rDrag.playerCrew = CREW_JACKALS;
        rDrag.startMode(cityNight, MODE_DRAG, 2, 1.f, 0, 505, 970.f, 100.f);
        CHECK(rDrag.openDrag(), "Azuria Bay MODE_DRAG should activate openDrag()");
        CHECK(fabsf(rDrag.b[0].x - (CityGrid::DRAG_X0 + 16.f)) < 2.f && fabsf(rDrag.b[0].z - (CityGrid::DRAG_Z - 2.2f)) < 1.f,
              "openDrag() spawn position mismatch (%.1f, %.1f)", rDrag.b[0].x, rDrag.b[0].z);
        int dragResets = 0, cool = 0, shifts = 0;
        for (int i = 0; i < 42 * 120; i++) {
            rDrag.events.clear();
            Input in{};
            in.manual = true;
            in.throttle = (rDrag.clock < 0.f) ? 0.65f : 1.f;
            if (rDrag.clock > 0.15f && cool <= 0 && rDrag.b[0].gear < 6 && rDrag.b[0].rpm > 0.85f) {
                in.shiftUp = true; cool = 24; shifts++;
            }
            if (cool > 0) cool--;
            if (rDrag.clock > 1.5f && rDrag.b[0].gear >= 3 && rDrag.b[0].tanks > 0 && rDrag.b[0].nitro <= 0) in.nitro = true;
            rDrag.step(in);
            for (const auto& e : rDrag.events) if (e.kind == RESET && e.rider == 0) dragResets++;
            if (rDrag.b[0].done > 0) break;
        }
        printf("[14b] Drag 1000m Straight: len=%.1f m, maxDeltaY=%.2f m, done=%.2f s, endX=%.1f, shifts=%d, resets=%d\n",
               de.len, dragMaxDY, rDrag.b[0].done, rDrag.b[0].x, shifts, dragResets);
        CHECK(dragMaxDY < 5.0f, "Drag 1000m strip grade too steep (maxDeltaY=%.2f m over 1000 m)", dragMaxDY);
        CHECK(rDrag.b[0].done > 0.f && dragResets == 0 && shifts >= 4,
              "openDrag() 1000m run failed (done=%.2f resets=%d shifts=%d)", rDrag.b[0].done, dragResets, shifts);

        // 14c. Realistic Fuel System: Consumption, Low-Fuel Warning & Empty Limp Mode
        Race rFuel;
        rFuel.mine = 0;
        rFuel.playerTune = maxed;
        rFuel.fuelEnabled = true;
        rFuel.fuel = 1.0f;
        rFuel.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 506, 0.f, 0.f);
        float px0, pz0, py0; G.edgePose(2, 80.f, 1, 0.f, px0, pz0, py0);
        rFuel.placeAt(rFuel.b[0], px0, pz0, py0, 28.f);
        rFuel.b[0].gear = 3;
        for (int i = 0; i < 6 * 120; i++) {
            Input in{}; in.manual = true; in.throttle = 1.f;
            rFuel.step(in);
        }
        const float fuelAfter6s = rFuel.fuel;
        CHECK(fuelAfter6s < 0.995f && fuelAfter6s > 0.80f && !rFuel.lowFuel && !rFuel.outOfFuel,
              "Fuel consumption abnormal after 6s WOT (fuel=%.4f low=%d out=%d)", fuelAfter6s, int(rFuel.lowFuel), int(rFuel.outOfFuel));

        // Low-fuel reserve flag (< 18%)
        rFuel.fuel = 0.14f;
        { Input in{}; in.manual = true; in.throttle = 0.6f; rFuel.step(in); }
        CHECK(rFuel.lowFuel && !rFuel.outOfFuel, "Low-fuel reserve warning did not trigger at 14%%");

        // Empty tank limp mode (caps speed around ~13 m/s and blocks NOS)
        rFuel.fuel = 0.f;
        rFuel.b[0].tanks = 2;
        rFuel.placeAt(rFuel.b[0], px0, pz0, py0, 10.f);
        for (int i = 0; i < 5 * 120; i++) {
            Input in{}; in.manual = true; in.throttle = 1.f; in.nitro = true;
            rFuel.step(in);
        }
        printf("[14c] Fuel System: after6sWOT=%.4f, outOfFuel=%d, limpSpeed=%.1f km/h, nitro=%.2f\n",
               fuelAfter6s, int(rFuel.outOfFuel), rFuel.b[0].speed * 3.6f, rFuel.b[0].nitro);
        CHECK(rFuel.outOfFuel && rFuel.b[0].speed <= 14.5f && rFuel.b[0].nitro <= 0.f,
              "Empty-tank limp mode failed (out=%d speed=%.2f m/s nitro=%.2f)",
              int(rFuel.outOfFuel), rFuel.b[0].speed, rFuel.b[0].nitro);

        // 14d. Port Bike Meet GPS reachability
        const auto& PL = cityPoiList();
        const CityPoi& meet = PL[13];
        CHECK(meet.kind == POI_MEET && std::string(meet.id) == "meet_port", "Expected POI[13] to be meet_port");
        auto rMeet = G.route(120.f, -305.f, 1.57f, meet.wx, meet.wz);
        printf("[14d] Port Bike Meet GPS from Place Masséna: %.0f m (%zu pts) cue='%s'\n",
               rMeet.distance, rMeet.pts.size(), rMeet.nextCue.c_str());
        CHECK(rMeet.pts.size() >= 3 && rMeet.distance > 700.f && rMeet.distance < 1500.f,
              "Port Bike Meet GPS invalid (dist=%.0f pts=%zu)", rMeet.distance, rMeet.pts.size());
    }

    // ---------------------------------------------------------------- 15. v4.1.0 Physics Realism: Wheelie Camera Guard, Solid OBB Buildings, Solid Car Collisions & Smart Braking Traffic AI
    {
        const CityGrid& G = cityGrid();

        // 15a. Wheelie Camera Anti-Clipping (3rd-person CHASE & 1st-person EYES at 38 deg wheelie!)
        {
            Race rc; rc.mine = 2;
            rc.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 601, 0.f, 0.f);
            float sx, sz, sy; G.edgePose(2, 120.f, 1, 0.f, sx, sz, sy);
            rc.placeAt(rc.b[0], sx, sz, sy, 22.f);
            rc.b[0].pitch = -0.66f; // full 38-degree wheelie!
            CamRig rigChase{};
            Camera cChase = cameraFor(rc, 0, CHASE, rigChase, 1.f / 60.f, 1.f);
            const float3 f = v3(sinf(sy), 0, cosf(sy));
            const float cp = cosf(-0.66f), sp = sinf(-0.66f);
            const float rdz = 0.05f - (-0.72f), rdy = 1.35f - 0.31f;
            const float3 riderHead = v3(rc.b[0].x, rc.b[0].y, rc.b[0].z) + f * (-0.72f + rdz * cp + rdy * sp) + v3(0, 0.31f - rdz * sp + rdy * cp, 0);
            const float chaseBackDist = -dot(cChase.eye - riderHead, f);
            const float chaseClear3D = simd_distance(cChase.eye, riderHead);

            CamRig rigEyes{};
            Camera cEyes = cameraFor(rc, 0, EYES, rigEyes, 1.f / 60.f, 1.f);
            // In 1st-person EYES, helmet rotates backward & upward with wheelie pitch so eye.y rises above flat 1.40 m!
            const float eyeHeightAboveBike = cEyes.eye.y - rc.b[0].y;
            printf("[15a] Wheelie 38 deg Camera: CHASE clear=%.2f m (back=%.2f m), EYES height=%.2f m\n",
                   chaseClear3D, chaseBackDist, eyeHeightAboveBike);
            CHECK(chaseBackDist >= 2.6f && chaseClear3D >= 2.7f,
                  "CHASE camera too close to rider during wheelie (back=%.2f dist=%.2f)", chaseBackDist, chaseClear3D);
            CHECK(eyeHeightAboveBike > 1.50f && cEyes.at.y > cEyes.eye.y - 2.2f,
                  "EYES camera did not follow wheelie pivot cleanly (h=%.2f atY-eyeY=%.2f)", eyeHeightAboveBike, cEyes.at.y - cEyes.eye.y);
        }

        // 15b. Solid 2D OBB Building & Monument Collisions (Place Masséna masts, Fontaine du Soleil, Bayview Motel, Gas Stations & Runtime OBBs)
        {
            auto mustBlock = [&](float tx, float tz, const char* lbl) {
                float x = tx, z = tz; float2 bn; float pen = 0.f;
                bool hit = G.collide(x, z, 0.65f, bn, pen);
                CHECK(hit && pen > 0.f, "Solid structure '%s' at (%.1f, %.1f) failed to block bike!", lbl, tx, tz);
            };
            mustBlock(152.f, -346.f, "Fontaine du Soleil");
            mustBlock(CityGrid::MASSENA_X - 26.f, CityGrid::MASSENA_Z - 14.f, "Place Massena Plensa Mast");
            mustBlock(2595.f, -442.5f, "Bayview Motor Inn");
            mustBlock(2290.f, -443.5f, "Route 99 Gas Shop");
            mustBlock(1235.f, -110.f, "Docks Warehouse");
            // Also verify runtime OBB registration works dynamically
            std::vector<CityGrid::SolidBox> rtTest = { CityGrid::makeSolid(120.f, -305.f, 2.5f, 2.5f, 0.4f) };
            G.setRuntimeSolids(rtTest);
            mustBlock(120.f, -305.f, "Runtime Building OBB");
            G.setRuntimeSolids({});
            printf("[15b] Solid 2D OBB Building/Landmark collisions verified (static + runtime OBBs)\n");
        }

        // 15c. Smart Traffic AI: Car approaching a stopped motorcycle in its lane MUST brake, light brake lamps, honk & stop cleanly WITHOUT hitting the bike!
        {
            Race rt; rt.mine = 0;
            rt.startMode(cityNight, MODE_ROAM, 1, 0.f, 1, 602, 0.f, 0.f);
            float cx0, cz0, cy0, bx0, bz0, by0;
            G.edgePose(2, 60.f, 1, 2.8f, cx0, cz0, cy0);
            G.edgePose(2, 108.f, 1, 2.8f, bx0, bz0, by0); // stopped bike 48 m ahead in the SAME lane!
            rt.carNav[0] = {2, 1, 60.f, 2.8f, 0.f, 0.f, 0.f};
            rt.car[0].x = cx0; rt.car[0].z = cz0; rt.car[0].yaw = cy0;
            rt.car[0].v = 16.f; rt.car[0].want = 16.f; rt.car[0].stop = 0.f; rt.car[0].hurt = 0.f; rt.car[0].model = 0;
            rt.placeAt(rt.b[0], bx0, bz0, by0, 0.f);
            float maxCarBrake = 0.f;
            int hitEv = 0, hornEv = 0;
            for (int i = 0; i < 6 * 120; i++) {
                rt.events.clear();
                Input in{}; in.manual = true;
                rt.step(in);
                maxCarBrake = std::max(maxCarBrake, rt.car[0].brake);
                for (const auto& e : rt.events) {
                    if (e.kind == HIT_CAR) hitEv++;
                    if (e.kind == HORN) hornEv++;
                }
            }
            const float stopGap = hypotf(rt.b[0].x - rt.car[0].x, rt.b[0].z - rt.car[0].z);
            printf("[15c] Smart Traffic AI (stopped bike ahead): carV=%.2f m/s, maxBrake=%.2f, stopGap=%.2f m, hits=%d, horns=%d\n",
                   rt.car[0].v, maxCarBrake, stopGap, hitEv, hornEv);
            CHECK(rt.car[0].v < 0.5f && maxCarBrake > 0.7f, "Traffic car failed to brake & stop for stopped bike (v=%.2f brake=%.2f)", rt.car[0].v, maxCarBrake);
            CHECK(hitEv == 0 && rt.b[0].falls == 0 && stopGap > 3.5f, "Traffic car collided with stopped bike (gap=%.2f hits=%d falls=%d)", stopGap, hitEv, rt.b[0].falls);
        }

        // 15d. Solid Anti-Tunneling Bike-vs-Car Collision: bike riding into a car (even with safe > 0!) can NEVER pass through the car!
        {
            Race rc2; rc2.mine = 0;
            rc2.startMode(cityNight, MODE_ROAM, 1, 0.f, 1, 603, 0.f, 0.f);
            float bx0, bz0, by0, cx0, cz0, cy0;
            G.edgePose(2, 100.f, 1, 2.8f, bx0, bz0, by0);
            G.edgePose(2, 114.f, 1, 2.8f, cx0, cz0, cy0);
            rc2.carNav[0] = {2, 1, 114.f, 2.8f, 0.f, 0.f, 0.f};
            rc2.car[0].x = cx0; rc2.car[0].z = cz0; rc2.car[0].yaw = cy0;
            rc2.car[0].v = 0.f; rc2.car[0].want = 0.f; rc2.car[0].stop = 20.f; rc2.car[0].model = 0;
            rc2.placeAt(rc2.b[0], bx0, bz0, by0, 11.f); // ram into rear bumper at 40 km/h with safe window!
            rc2.b[0].safe = 5.f;
            bool passedThrough = false;
            const float cfx = sinf(cy0), cfz = cosf(cy0);
            for (int i = 0; i < 180; i++) {
                Input in{}; in.manual = true; in.throttle = 1.f;
                rc2.step(in);
                const float along = (rc2.b[0].x - rc2.car[0].x) * cfx + (rc2.b[0].z - rc2.car[0].z) * cfz;
                if (along > -1.0f) passedThrough = true; // bike center penetrated past rear of car!
            }
            printf("[15d] Solid Bike-vs-Car Collision (safe>0 ram): passedThrough=%d, finalBikeV=%.2f m/s\n",
                   int(passedThrough), rc2.b[0].speed);
            CHECK(!passedThrough, "Bike passed through solid traffic car!");
        }
    }

    // 16. v4.2.0 Nice Plan Fidelity, 0 deg Flat Seafront Camber, Zero Road Crossings, Realistic Stoppie & Motorcycle Engine DSP!
    {
        const CityGrid& G = cityGrid();

        // 16a. Seafront Road Lateral Tilt MUST be completely flat (~0.0 deg camber across Promenade des Anglais, Quai des États-Unis, Rauba-Capeù, Quai Lunel & Route 99!)
        float maxSeaTiltDeg = 0.f;
        int seaEdgesChecked = 0;
        for (size_t ei = 0; ei < G.edges.size(); ei++) {
            const auto& e = G.edges[ei];
            if (!e.seafront) continue;
            seaEdgesChecked++;
            for (float s = 8.f; s < e.len - 8.f; s += 16.f) {
                float cx, cz, cyaw;
                G.edgePose(int(ei), s, 1, 0.f, cx, cz, cyaw);
                const float rtx = cosf(cyaw), rtz = -sinf(cyaw);
                const float eL = G.elevation(cx - rtx * e.halfW, cz - rtz * e.halfW);
                const float eR = G.elevation(cx + rtx * e.halfW, cz + rtz * e.halfW);
                const float deg = atan2f(fabsf(eR - eL), 2.f * e.halfW) * (180.f / 3.14159265f);
                maxSeaTiltDeg = std::max(maxSeaTiltDeg, deg);
            }
        }
        printf("[16a] Seafront Road Camber (%d coastal edges): maxLateralTilt=%.2f deg\n", seaEdgesChecked, maxSeaTiltDeg);
        CHECK(seaEdgesChecked >= 9 && maxSeaTiltDeg < 1.5f, "Seafront road is tilted! maxLateralTilt=%.2f deg", maxSeaTiltDeg);

        // 16b. Zero Unintended Polyline-to-Polyline Road Crossings across the entire Nice + A8 + Route 99 + Bayview network!
        auto segInter = [](float2 p1, float2 p2, float2 p3, float2 p4) -> bool {
            auto cross = [](float2 a, float2 b, float2 c) {
                return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            };
            float d1 = cross(p3, p4, p1), d2 = cross(p3, p4, p2);
            float d3 = cross(p1, p2, p3), d4 = cross(p1, p2, p4);
            return ((d1 > 0.f && d2 < 0.f) || (d1 < 0.f && d2 > 0.f))
                && ((d3 > 0.f && d4 < 0.f) || (d3 < 0.f && d4 > 0.f));
        };
        int crossCount = 0;
        for (size_t i = 0; i < G.edges.size(); i++) {
            const auto& ei = G.edges[i];
            for (size_t j = i + 1; j < G.edges.size(); j++) {
                const auto& ej = G.edges[j];
                const bool shareA = (ei.a == ej.a || ei.a == ej.b);
                const bool shareB = (ei.b == ej.a || ei.b == ej.b);
                for (size_t ki = 0; ki + 1 < ei.pts.size(); ki++) {
                    for (size_t kj = 0; kj + 1 < ej.pts.size(); kj++) {
                        if (shareA && ki == 0 && ((kj == 0 && ej.a == ei.a) || (kj + 2 == ej.pts.size() && ej.b == ei.a))) continue;
                        if (shareB && ki + 2 == ei.pts.size() && ((kj == 0 && ej.a == ei.b) || (kj + 2 == ej.pts.size() && ej.b == ei.b))) continue;
                        if (segInter(ei.pts[ki], ei.pts[ki + 1], ej.pts[kj], ej.pts[kj + 1])) {
                            crossCount++;
                            fprintf(stderr, "Road crossing: %s x %s\n", ei.name, ej.name);
                            break;
                        }
                    }
                }
            }
        }
        printf("[16b] Nice + A8 + Bayview Road Network Integrity: %zu nodes, %zu edges, crossings=%d\n",
               G.nodes.size(), G.edges.size(), crossCount);
        CHECK(crossCount == 0, "Expected 0 unintended road crossings, found %d", crossCount);

        // 16c. Realistic Progressive Fork-Load & Wet-Sensitive Stoppie Physics
        {
            Race rDry; rDry.mine = 0;
            rDry.startMode(cityNight, MODE_ROAM, 1, 0.f, 0, 701, 0.f, 0.f);
            float sx, sz, sy; G.edgePose(1, 80.f, 1, 0.f, sx, sz, sy);
            rDry.placeAt(rDry.b[0], sx, sz, sy, 26.f);
            float earlyStoppie = 0.f, peakDry = 0.f;
            for (int t = 0; t < 85; t++) {
                Input in{}; in.manual = true; in.frontBrake = 1.f;
                rDry.step(in);
                if (t < 10) earlyStoppie = std::max(earlyStoppie, rDry.stoppie);
                peakDry = std::max(peakDry, rDry.stoppie);
            }
            // Now test on rain-soaked wet road (wet = 0.90) -> stoppie must be strongly suppressed!
            Track wetTrack = cityNight;
            wetTrack.def.wet = 0.90f;
            Race rWet; rWet.mine = 0;
            rWet.startMode(wetTrack, MODE_ROAM, 1, 0.f, 0, 702, 0.f, 0.f);
            rWet.placeAt(rWet.b[0], sx, sz, sy, 26.f);
            float peakWet = 0.f;
            for (int t = 0; t < 85; t++) {
                Input in{}; in.manual = true; in.frontBrake = 1.f;
                rWet.step(in);
                peakWet = std::max(peakWet, rWet.stoppie);
            }
            printf("[16c] Realistic Stoppie: early(10t)=%.4f rad, peakDry=%.3f rad, peakWet=%.3f rad\n",
                   earlyStoppie, peakDry, peakWet);
            CHECK(earlyStoppie < 0.015f, "Stoppie jumped instantly on first 10 ticks (too arcade!): %.4f", earlyStoppie);
            CHECK(peakDry > 0.05f && peakDry <= 0.39f, "Dry stoppie out of realistic range: %.3f", peakDry);
            CHECK(peakWet < peakDry * 0.45f, "Wet road did not realistically suppress stoppie (wet=%.3f dry=%.3f)", peakWet, peakDry);
        }

        // 16d. Motorcycle Engine DSP stability across all 7 bike classes (idle, cruise, redline, overrun decel)
        {
            const char* const name[] = {"supermoto", "bagger", "triple", "four", "cruiser", "scrambler", "single"};
            static_assert(std::size(name) == std::size(RECORDED));
            for (int i = 0; i < int(std::size(RECORDED)); i++) {
                const std::string voice = (std::filesystem::path(__FILE__).parent_path().parent_path() / "assets/moto" / (std::string(name[i]) + ".voice")).string();
                CHECK(loadVoice(voice, RECORDED[i]), "A recorded engine cannot be read: %s", voice.c_str());
            }
            float maxPeak = 0.f;
            bool allFinite = true;
            for (int bk = 0; bk < BIKES(); bk++) {
                Engine eng;
                eng.set(bk, 100 + bk);
                const EngineSpec& es = engineSpec(bk);
                const float revs[4] = { es.idle, es.idle + (es.redline - es.idle) * 0.45f, es.redline * 0.96f, es.redline * 0.65f };
                const float gas[4]  = { 0.05f, 0.60f, 1.00f, 0.00f };
                for (int ph = 0; ph < 4; ph++) {
                    for (int s = 0; s < 1200; s++) {
                        float y = eng.tick(revs[ph], gas[ph]);
                        if (!std::isfinite(y)) allFinite = false;
                        maxPeak = std::max(maxPeak, fabsf(y));
                    }
                }
            }
            printf("[16d] Motorcycle Engine DSP (7 bikes x 4 regimes): finite=%d, maxPeak=%.3f\n", int(allFinite), maxPeak);
            CHECK(allFinite && maxPeak > 0.05f && maxPeak < 3.5f, "Engine DSP output abnormal (finite=%d peak=%.3f)", int(allFinite), maxPeak);
        }

        // 16e. Authentic IGN Nice Topographic Relief (flat plain + Paillon valley vs Colline du Château, Mont Boron, Cimiez & Fabron hills!)
        {
            const float hProm    = G.elevation(  80.f, -425.f); // Promenade des Anglais / Opéra
            const float hMassena = G.elevation( 120.f, -305.f); // Place Masséna alluvial plain
            const float hPaillon = G.elevation( 735.f,  225.f); // Vallée du Paillon (Acropolis)
            const float hChateau = G.elevation( 745.f, -355.f); // Colline du Château rock summit
            const float hPort    = G.elevation( 955.f, -485.f); // Port Lympia water-level quay
            const float hBoron   = G.elevation(1410.f,   80.f); // Mont Boron / Mont Alban ridge East of Port Lympia
            const float hCimiez  = G.elevation( 235.f,  515.f); // Colline de Cimiez hill (Arènes de Cimiez) beside Bretelle A8
            const float hFabron  = G.elevation(-1120.f, 100.f); // Western Fabron / La Madeleine hills
            printf("[16e] IGN Nice Relief: Prom=%.1fm Masséna=%.1fm Paillon=%.1fm Port=%.1fm | Château=%.1fm Cimiez=%.1fm Fabron=%.1fm MontBoron=%.1fm\n",
                   hProm, hMassena, hPaillon, hPort, hChateau, hCimiez, hFabron, hBoron);
            CHECK(fabsf(hProm - 5.8f) < 0.2f && fabsf(hPort - 5.8f) < 0.2f, "Seafront must stay dead-flat at 5.8m (Prom=%.2f Port=%.2f)", hProm, hPort);
            CHECK(hMassena < 9.5f && hPaillon < 22.f, "Alluvial center & Paillon valley must stay low (Masséna=%.1f Paillon=%.1f)", hMassena, hPaillon);
            CHECK(hChateau > 58.f, "Colline du Château summit too low (%.1fm)", hChateau);
            CHECK(hBoron > 85.f && hBoron > hPort + 75.f, "Mont Boron ridge East of Port Lympia too low (%.1fm)", hBoron);
            CHECK(hCimiez > 45.f && hCimiez > hPaillon + 20.f, "Colline de Cimiez must rise clearly above Paillon valley (Cimiez=%.1f Paillon=%.1f)", hCimiez, hPaillon);
            CHECK(hFabron > 50.f, "Western Fabron/Madeleine hills too low (%.1fm)", hFabron);
        }

        // 16f. v4.4.0 Road Smoothness, Zero Sharp Junctions, 100% Drivable Gas Stations & Structured Turn-by-Turn Sat-Nav GPS
        {
            float maxSlopeAll = 0.f, maxTiltAll = 0.f;
            int steepCount = 0, tiltedCount = 0;
            for (size_t ei = 0; ei < G.edges.size(); ei++) {
                const auto& e = G.edges[ei];
                float eSlope = 0.f, eTilt = 0.f;
                float prevY = 0.f; bool hasPrev = false;
                for (float s = 6.f; s <= e.len - 6.f; s += 10.f) {
                    float cx, cz, cyaw; G.edgePose(int(ei), s, 1, 0.f, cx, cz, cyaw);
                    float yc = G.elevation(cx, cz);
                    if (hasPrev) eSlope = std::max(eSlope, fabsf(yc - prevY) / 10.f);
                    prevY = yc; hasPrev = true;
                    float rtx = cosf(cyaw), rtz = -sinf(cyaw);
                    float yL = G.elevation(cx - rtx * e.halfW, cz - rtz * e.halfW);
                    float yR = G.elevation(cx + rtx * e.halfW, cz + rtz * e.halfW);
                    float tilt = atan2f(fabsf(yR - yL), 2.f * e.halfW) * (180.f / 3.14159265f);
                    eTilt = std::max(eTilt, tilt);
                }
                maxSlopeAll = std::max(maxSlopeAll, eSlope);
                maxTiltAll  = std::max(maxTiltAll, eTilt);
                if (eSlope > 0.12f) steepCount++;
                if (eTilt  > 2.5f)  tiltedCount++;
            }
            int sharpJunc = 0;
            for (size_t ni = 0; ni < G.nodes.size(); ni++) {
                const auto& nd = G.nodes[ni];
                std::vector<float> angs;
                for (int ei : nd.adj) {
                    const auto& e = G.edges[size_t(ei)];
                    float2 d = (e.a == int(ni)) ? (e.pts[1] - e.pts[0]) : (e.pts[e.pts.size() - 2] - e.pts.back());
                    angs.push_back(atan2f(d.y, d.x));
                }
                std::sort(angs.begin(), angs.end());
                for (size_t k = 0; k < angs.size(); k++) {
                    float diff = angs[(k + 1) % angs.size()] - angs[k];
                    if (k + 1 == angs.size()) diff += 6.2831853f;
                    if (diff * (180.f / 3.14159265f) < 30.f) sharpJunc++;
                }
            }
            // All 3 Gas Stations + Port Bike Meet forecourts must be 100% open asphalt with zero invisible wall collisions
            struct OpenCheck { const char* name; float x, z; };
            const OpenCheck stations[4] = {
                {"Station Promenade Ouest", -568.f, -468.f},
                {"Aire Autoroute A8",       1460.f,  500.f},
                {"Bayview Route 99 Gas",    2290.f, -458.f},
                {"Port Bike Meet",           940.f, -494.f}
            };
            int blockedStations = 0;
            for (const auto& st : stations) {
                float sx = st.x, sz = st.z;
                float2 bn; float pen = 0.f;
                if (G.collide(sx, sz, 0.65f, bn, pen) || G.distFromAsphalt(st.x, st.z) > 0.f) {
                    blockedStations++;
                    fprintf(stderr, "Blocked station/meet: %s (pen=%.2f fa=%.2f)\n", st.name, pen, G.distFromAsphalt(st.x, st.z));
                }
            }
            // Structured Sat-Nav GPS Turn-by-Turn Verification (Promenade -> Jean-Médecin -> Cimiez)
            float gx, gz, gyaw; G.edgePose(2, 160.f, 1, 0.f, gx, gz, gyaw);
            auto satNav = G.route(gx, gz, gyaw, 310.f, 475.f);
            printf("[16f] v4.4.0 Audit: maxSlope=%.1f%% (steep=%d), maxTilt=%.2f deg (tilted=%d), sharpJunc=%d, blockedStations=%d | SatNav dir=%d dist=%.0fm street='%s'\n",
                   maxSlopeAll * 100.f, steepCount, maxTiltAll, tiltedCount, sharpJunc, blockedStations,
                   satNav.turnDir, satNav.turnDist, satNav.nextStreet.c_str());
            CHECK(steepCount == 0 && maxSlopeAll <= 0.12f, "Found %d steep roads (maxSlope=%.1f%%)", steepCount, maxSlopeAll * 100.f);
            CHECK(tiltedCount == 0 && maxTiltAll <= 2.5f, "Found %d tilted roads (maxTilt=%.2f deg)", tiltedCount, maxTiltAll);
            CHECK(sharpJunc == 0, "Found %d sharp junctions (<30 deg)", sharpJunc);
            CHECK(blockedStations == 0, "%d gas stations / meet forecourts are blocked!", blockedStations);
            CHECK(satNav.turnDir == -1 && satNav.turnDist > 100.f && satNav.turnDist < 450.f && !satNav.nextStreet.empty(),
                  "Structured Sat-Nav turn guidance invalid (dir=%d dist=%.0f street='%s')",
                  satNav.turnDir, satNav.turnDist, satNav.nextStreet.c_str());
        }

        // 16g. Local Radio Track Decoding & Bounded Memory Check (WAV fallback & decodeAudioFile parity)
        {
            namespace fs = std::filesystem;
            const fs::path tmpDir = fs::temp_directory_path() / ("hr-radio-test-" + std::to_string(getpid()));
            const fs::path stDir = tmpDir / "radio" / "test_fm";
            fs::create_directories(stDir);
            const std::string wavPath = (stDir / "tone.wav").string();
            const uint32_t sr = 24000, nFrames = 4800; // 0.2 s at 24 kHz -> 9600 frames at 48 kHz
            const uint16_t ch = 2, bits = 16;
            const uint32_t dataBytes = nFrames * ch * (bits / 8);
            const uint32_t riffSize = 36 + dataBytes;
            FILE* wf = fopen(wavPath.c_str(), "wb");
            CHECK(wf != nullptr, "Could not create temp WAV test file");
            if (wf) {
                auto w16 = [&](uint16_t v){ uint8_t b[2]={uint8_t(v&255),uint8_t(v>>8)}; fwrite(b,1,2,wf); };
                auto w32 = [&](uint32_t v){ uint8_t b[4]={uint8_t(v&255),uint8_t((v>>8)&255),uint8_t((v>>16)&255),uint8_t(v>>24)}; fwrite(b,1,4,wf); };
                fwrite("RIFF",1,4,wf); w32(riffSize); fwrite("WAVEfmt ",1,8,wf); w32(16);
                w16(1); w16(ch); w32(sr); w32(sr * ch * 2); w16(ch * 2); w16(bits);
                fwrite("data",1,4,wf); w32(dataBytes);
                for (uint32_t i = 0; i < nFrames; ++i) {
                    int16_t sl = int16_t(sinf(6.2831853f * 440.f * float(i) / float(sr)) * 16000.f);
                    int16_t srS = int16_t(sinf(6.2831853f * 660.f * float(i) / float(sr)) * 12000.f);
                    w16(uint16_t(sl)); w16(uint16_t(srS));
                }
                fclose(wf);
            }
            auto tunes = radioTunesFor("test_fm", tmpDir.string(), tmpDir.string());
            float peakL = 0.f, peakR = 0.f;
            if (!tunes.empty() && tunes[0]) {
                for (float v : tunes[0]->l) peakL = std::max(peakL, fabsf(v));
                for (float v : tunes[0]->r) peakR = std::max(peakR, fabsf(v));
            }
            printf("[16g] Radio local WAV decode: tracks=%zu len=%d peak=(%.2f,%.2f)\n",
                   tunes.size(), tunes.empty() ? 0 : tunes[0]->len(), peakL, peakR);
            CHECK(tunes.size() == 1 && tunes[0]->len() >= 9500 && tunes[0]->len() <= 9700,
                  "Local WAV resample to 48 kHz failed (tracks=%zu len=%d)", tunes.size(), tunes.empty() ? 0 : tunes[0]->len());
            CHECK(peakL > 0.35f && peakR > 0.25f && tunes[0]->name == "tone",
                  "Decoded WAV waveform/name invalid (peak=%.2f,%.2f name=%s)", peakL, peakR, tunes.empty() ? "" : tunes[0]->name.c_str());
            fs::remove_all(tmpDir);
        }

        // 16h. Evolving Engine Timbre (Stock vs Stage 3) & Smooth Radio Crossfade / BPM Sync
        {
            for (int bIdx = 0; bIdx < BIKES(); ++bIdx) {
                Engine eStock, eTuned;
                eStock.set(bIdx, 42);
                eTuned.set(bIdx, 42);
                const float rpm = engineSpec(bIdx).idle + (engineSpec(bIdx).redline - engineSpec(bIdx).idle) * .72f;
                snd::Filter hi0(1200.f, 1.f), hi1(1200.f, 1.f);
                double e0 = 0.0, e1 = 0.0;
                float pk0 = 0.f, pk1 = 0.f;
                const int N = 48000 / 3; // 0.33 s
                for (int i = 0; i < N; ++i) {
                    const float s0 = eStock.tick(rpm, 1.f, 0.f);
                    const float s1 = eTuned.tick(rpm, 1.f, 1.f);
                    CHECK(std::isfinite(s0) && std::isfinite(s1), "Non-finite engine sample on bike %d", bIdx);
                    pk0 = std::max(pk0, fabsf(s0));
                    pk1 = std::max(pk1, fabsf(s1));
                    hi0(s0); hi1(s1);
                    if (i > 4000) { e0 += hi0.bp * hi0.bp; e1 += hi1.bp * hi1.bp; }
                }
                CHECK(pk0 < 1.5f && pk1 < 1.5f && e1 > e0 * 1.08,
                      "Bike %d Stage 3 timbre did not brighten/growl (e0=%.4f e1=%.4f pk1=%.2f)", bIdx, e0, e1, pk1);
            }

            // The wind of speed: nothing in town traffic, louder with every gear, never a click, and different in each ear
            {
                float before = -99.f;
                for (float kmh : {0.f, 50.f, 90.f, 130.f, 180.f, 230.f, 290.f}) {
                    Rush air; double e = 0.0; float l = 0.f, r = 0.f, was = 0.f, step = 0.f, apart = 0.f;
                    for (int i = 0; i < 48000 * 4; i++) {
                        air(kmh / 3.6f / 62.f, l, r);
                        CHECK(std::isfinite(l) && std::isfinite(r), "Non-finite wind at %.0f km/h", kmh);
                        if (i > 48000) { e += l * l; apart = std::max(apart, fabsf(l - r)); }
                        step = std::max(step, fabsf(l - was)); was = l;
                    }
                    const float dB = float(10 * log10(e / (48000 * 3) + 1e-10));
                    CHECK(kmh > 0 || dB < -90.f, "Wind while standing still: %.1f dB", dB);
                    CHECK(kmh != 50.f || dB < -48.f, "Wind too loud in town: %.1f dB", dB);
                    CHECK(kmh <= 0 || dB > before + 1.f, "Wind does not rise with speed: %.1f dB at %.0f km/h", dB, kmh);
                    CHECK(kmh < 230.f || (dB > -25.f && dB < -15.f && apart > .05f), "Wind at speed: %.1f dB, %.2f apart", dB, apart);
                    CHECK(step < .25f, "Click in the wind: %.2f", step);
                    before = dB;
                }
                printf("[16h] Wind of speed: %.1f dB at 290 km/h\n", before);
            }

            // The bike against things: the recorded knocks are heard, and rubbing along does not repeat them
            {
                const std::string bank = (std::filesystem::path(__FILE__).parent_path().parent_path() / "assets/moto/hits.pcm").string();
                CHECK(hitBank.load(bank), "The knocks cannot be read: %s", bank.c_str());
                Race hit; hit.trk = &cityNight; hit.b.resize(1); hit.t = 5.f;
                auto heard = [&](Sound& s) { std::vector<float> L(9600), R(9600); s.render(L.data(), R.data(), nullptr, nullptr, 9600); double e = 0; for (float v : L) e += double(v) * v; return float(10 * log10(e / 9600 + 1e-12)); };
                // the engine idles all along: a knock must stand well above it
                auto idling = [&](Sound& s) { s.musicOn = 0.f; s.listen(hit, v3(0, 2, 0), v3(0, 2, 10), 1/60.f, 1.f, 0.f, 0.f, true); for (int i = 0; i < 10; ++i) heard(s); return heard(s); };
                for (int kind : {HIT_RAIL, CLIP, BUMP, HIT_CAR, FELL}) {
                    Sound s; const float before = idling(s);
                    Event e{}; e.kind = kind; e.rider = 0; e.power = .8f; s.impact(hit, e, 1.f, 0.f);
                    const float dB = heard(s); CHECK(dB > before + 4.f, "Impact %d is not heard: %.1f dB over an engine at %.1f dB", kind, dB, before);
                }
                Sound s; const float before = idling(s);
                Event e{}; e.kind = BUMP; e.rider = 0; e.power = .5f; s.impact(hit, e, 1.f, 0.f);
                for (int i = 0; i < 12; ++i) heard(s);
                hit.t += .1f; s.impact(hit, e, 1.f, 0.f);
                CHECK(heard(s) < before + 2.f, "The same rub is heard again at once");
                printf("[16i] Knocks against things are heard\n");
            }

            // Radio crossfade smoothness & playlist BPM progression
            Sound snd;
            snd.fxOn = 0.f; snd.musicOn = 1.f;
            auto makeTone = [](float hz, float bpm, int len, const char* nm) {
                auto t = std::make_shared<Tune>();
                t->bpm = bpm; t->name = nm; t->l.resize(len); t->r.resize(len);
                for (int i = 0; i < len; ++i) {
                    const float v = 0.45f * sinf(6.2831853f * hz * float(i) / 48000.f);
                    t->l[i] = v; t->r[i] = v;
                }
                return t;
            };
            Race dummy; dummy.trk = &cityNight; dummy.b.resize(1);
            snd.listen(dummy, v3(0, 2, 0), v3(0, 2, 10), 1/60.f, 0.f, 0.f, 1.f, true);
            snd.songs({makeTone(220.f, 118.f, 9600, "T1"), makeTone(330.f, 142.f, 9600, "T2")});
            std::vector<float> L(4800), R(4800);
            snd.render(L.data(), R.data(), nullptr, nullptr, 4800);
            CHECK(fabsf(snd.songBpm.load() - 118.f) < .5f, "Initial radio BPM mismatch: %.1f", snd.songBpm.load());
            snd.collectSongs(); // main-thread cleanup before next station switch
            // Switch station mid-song: verify smooth crossfade (no harsh click) and immediate BPM update.
            snd.songs({makeTone(520.f, 134.f, 4800, "S2A"), makeTone(440.f, 150.f, 9600, "S2B")});
            const float prevEnd = L.back();
            snd.render(L.data(), R.data(), nullptr, nullptr, 4800);
            CHECK(fabsf(snd.songBpm.load() - 134.f) < .5f, "Switched station BPM mismatch: %.1f", snd.songBpm.load());
            float maxStep = fabsf(L[0] - prevEnd), maxAbs = 0.f;
            for (size_t i = 0; i < L.size(); ++i) {
                CHECK(std::isfinite(L[i]) && std::isfinite(R[i]), "Non-finite radio sample");
                maxAbs = std::max(maxAbs, std::max(fabsf(L[i]), fabsf(R[i])));
                if (i) maxStep = std::max(maxStep, fabsf(L[i] - L[i - 1]));
            }
            CHECK(maxStep < 0.12f && maxAbs <= 0.72f, "Radio switch click or clipping (step=%.3f peak=%.3f)", maxStep, maxAbs);
            // Advance past S2A (4800 frames) -> playlist automatically rolls to S2B (150 BPM).
            snd.render(L.data(), R.data(), nullptr, nullptr, 4800);
            CHECK(fabsf(snd.songBpm.load() - 150.f) < .5f, "Playlist rollover BPM mismatch: %.1f", snd.songBpm.load());
            printf("[16h] Audio: 7-bike Stage 3 timbre & smooth FM crossfade/BPM sync OK (step=%.4f peak=%.3f)\n", maxStep, maxAbs);
        }
    }

    if (failures == 0) {
        printf("\nALL_NFSTEST_PASSED\n");
        return 0;
    }
    fprintf(stderr, "\nNFSTEST_FAILED (%d failures)\n", failures);
    return 1;
}
