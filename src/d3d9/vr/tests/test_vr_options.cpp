#include "test.h"

#include "../vr_options.h"

using namespace dxvk;


TEST_CASE(options_default_to_snap_turn) {
  VrOptions options;
  CHECK(!options.smoothTurn);
  CHECK_NEAR(options.smoothTurnSpeed, 120.0f, 1e-6);
}


TEST_CASE(options_round_trip_through_the_file_format) {
  VrOptions written;
  written.smoothTurn = true;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK(read.smoothTurn);

  written.smoothTurn = false;
  read.smoothTurn = true;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK(!read.smoothTurn);
}


TEST_CASE(options_parser_ignores_comments_sections_and_case) {
  VrOptions options;
  vrParseOptions("; comment\n# another\n[VR]\r\n  SMOOTHturn = 1 \r\nother=3\n", options);
  CHECK(options.smoothTurn);
}


TEST_CASE(options_parser_keeps_values_it_cannot_read) {
  VrOptions options;
  options.smoothTurn = true;

  vrParseOptions("", options);
  CHECK(options.smoothTurn);

  vrParseOptions("SmoothTurn=maybe\nSmoothTurn\n=1\n", options);
  CHECK(options.smoothTurn);

  vrParseOptions("SmoothTurn=0", options);
  CHECK(!options.smoothTurn);
}


TEST_CASE(options_round_trip_the_turn_speed) {
  VrOptions written;
  written.smoothTurnSpeed = 210.0f;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK_NEAR(read.smoothTurnSpeed, 210.0f, 1e-6);
}


TEST_CASE(options_parser_limits_the_turn_speed) {
  VrOptions options;
  vrParseOptions("SmoothTurnSpeed=5000", options);
  CHECK_NEAR(options.smoothTurnSpeed, 360.0f, 1e-6);

  vrParseOptions("SmoothTurnSpeed=1", options);
  CHECK_NEAR(options.smoothTurnSpeed, 30.0f, 1e-6);

  vrParseOptions("SmoothTurnSpeed=-4", options);
  CHECK_NEAR(options.smoothTurnSpeed, 30.0f, 1e-6);

  vrParseOptions("SmoothTurnSpeed=fast", options);
  CHECK_NEAR(options.smoothTurnSpeed, 30.0f, 1e-6);
}


TEST_CASE(turn_speed_slider_positions) {
  CHECK_NEAR(vrSmoothTurnStepToSpeed(0), 30.0f, 1e-6);
  CHECK_NEAR(vrSmoothTurnStepToSpeed(3), 120.0f, 1e-6);
  CHECK_NEAR(vrSmoothTurnStepToSpeed(VrSmoothTurnSpeedSteps - 1), 360.0f, 1e-6);
  CHECK_NEAR(vrSmoothTurnStepToSpeed(99), 360.0f, 1e-6);

  CHECK(vrSmoothTurnSpeedToStep(120.0f) == 3);
  CHECK(vrSmoothTurnSpeedToStep(134.0f) == 3);
  CHECK(vrSmoothTurnSpeedToStep(136.0f) == 4);
  CHECK(vrSmoothTurnSpeedToStep(1.0f) == 0);
  CHECK(vrSmoothTurnSpeedToStep(9000.0f) == VrSmoothTurnSpeedSteps - 1);
}


TEST_CASE(options_round_trip_the_pipboy_size) {
  VrOptions options;
  CHECK_NEAR(options.pipBoyScale, 1.0f, 1e-6);

  VrOptions written;
  written.pipBoyScale = 1.75f;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK_NEAR(read.pipBoyScale, 1.75f, 1e-6);
}


TEST_CASE(options_parser_limits_the_pipboy_size) {
  VrOptions options;
  vrParseOptions("PipBoyScale=9", options);
  CHECK_NEAR(options.pipBoyScale, 2.0f, 1e-6);

  vrParseOptions("PipBoyScale=0.5", options);
  CHECK_NEAR(options.pipBoyScale, 1.0f, 1e-6);

  vrParseOptions("PipBoyScale=big", options);
  CHECK_NEAR(options.pipBoyScale, 1.0f, 1e-6);
}


TEST_CASE(pipboy_size_positions) {
  CHECK_NEAR(vrPipBoyStepToScale(0), 1.0f, 1e-6);
  CHECK_NEAR(vrPipBoyStepToScale(2), 1.5f, 1e-6);
  CHECK_NEAR(vrPipBoyStepToScale(VrPipBoyScaleSteps - 1), 2.0f, 1e-6);
  CHECK_NEAR(vrPipBoyStepToScale(99), 2.0f, 1e-6);

  CHECK(vrPipBoyScaleToStep(1.0f) == 0);
  CHECK(vrPipBoyScaleToStep(1.3f) == 1);
  CHECK(vrPipBoyScaleToStep(0.2f) == 0);
  CHECK(vrPipBoyScaleToStep(5.0f) == VrPipBoyScaleSteps - 1);
}


TEST_CASE(options_round_trip_the_pipboy_angle) {
  VrOptions options;
  CHECK_NEAR(options.pipBoyAngle, 0.0f, 1e-6);

  VrOptions written;
  written.pipBoyAngle = 45.0f;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK_NEAR(read.pipBoyAngle, 45.0f, 1e-6);

  // Back to the game's placement
  vrParseOptions("PipBoyAngle=0", read);
  CHECK_NEAR(read.pipBoyAngle, 0.0f, 1e-6);
}


TEST_CASE(options_parser_limits_the_pipboy_angle) {
  VrOptions options;
  vrParseOptions("PipBoyAngle=400", options);
  CHECK_NEAR(options.pipBoyAngle, 90.0f, 1e-6);

  vrParseOptions("PipBoyAngle=-30", options);
  CHECK_NEAR(options.pipBoyAngle, 90.0f, 1e-6);

  vrParseOptions("PipBoyAngle=tilted", options);
  CHECK_NEAR(options.pipBoyAngle, 90.0f, 1e-6);
}


TEST_CASE(pipboy_angle_positions) {
  CHECK_NEAR(vrPipBoyStepToAngle(0), 0.0f, 1e-6);
  CHECK_NEAR(vrPipBoyStepToAngle(3), 45.0f, 1e-6);
  CHECK_NEAR(vrPipBoyStepToAngle(99), 90.0f, 1e-6);

  CHECK(vrPipBoyAngleToStep(0.0f) == 0);
  CHECK(vrPipBoyAngleToStep(40.0f) == 3);
  CHECK(vrPipBoyAngleToStep(-10.0f) == 0);
  CHECK(vrPipBoyAngleToStep(500.0f) == VrPipBoyAngleSteps - 1);
}


TEST_CASE(options_round_trip_the_manual_reload) {
  VrOptions options;
  CHECK(options.manualReload);

  VrOptions written;
  written.manualReload = false;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK(!read.manualReload);

  vrParseOptions("ManualReload=1", read);
  CHECK(read.manualReload);
}


TEST_CASE(options_round_trip_the_physical_sneak) {
  VrOptions options;
  CHECK(!options.physicalSneak);

  VrOptions written;
  written.physicalSneak = true;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK(read.physicalSneak);

  vrParseOptions("physicalsneak=0", read);
  CHECK(!read.physicalSneak);
}


TEST_CASE(options_round_trip_the_roomscale) {
  VrOptions options;
  CHECK(!options.roomscale);

  VrOptions written;
  written.roomscale = true;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK(read.roomscale);

  vrParseOptions("roomscale=0", read);
  CHECK(!read.roomscale);
}


TEST_CASE(options_round_trip_the_eye_tracked_foveation) {
  VrOptions options;
  CHECK(!options.foveation);

  VrOptions written;
  written.foveation = true;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK(read.foveation);

  vrParseOptions("EyeTrackedFoveation=0", read);
  CHECK(!read.foveation);
}


TEST_CASE(options_round_trip_the_performance_mode) {
  VrOptions options;
  CHECK(!options.hideDecals);

  VrOptions written;
  written.hideDecals = true;

  VrOptions read;
  vrParseOptions(vrFormatOptions(written), read);
  CHECK(read.hideDecals);

  vrParseOptions("hidedecals=0", read);
  CHECK(!read.hideDecals);
}


TEST_CASE(options_ignore_the_removed_adaptive_performance_mode) {
  VrOptions read;
  vrParseOptions("[VR]\nPerformanceMode=1\n", read);
  CHECK(!read.hideDecals);
}

TEST_CASE(graphics_all_menu_values_round_trip) {
  VrOptions a;
  for (unsigned k=0;k<VrGraphics::Count;k++) {
    auto& e=VrGraphics::entries[k];
    CHECK(e.count<=e.names.size() && e.initial<e.count);
    for (unsigned v=0;v<e.count;v++) {
      a.graphics.index[k]=v;
      VrOptions b;
      vrParseOptions(vrFormatOptions(a),b);
      CHECK(a.graphics.index==b.graphics.index);
    }
  }
}

TEST_CASE(graphics_launcher_and_invalid_overrides) {
  VrOptions o;
  vrParseOptions("[VR]\nManualReload=1\nAOQuality=9999\nRenderResolution=-1\nOutputResolution=abc",o);
  auto& g=o.graphics;
  CHECK(g.index==VrGraphics{}.index);
  CHECK(g.quality(VrGraphics::Ao,512)==512);
  CHECK(g.quality(VrGraphics::Sun,0)==0);
  CHECK_NEAR(g.strength(),3.f,1e-5);
  CHECK_NEAR(g.darkness(),.42f,1e-5);
  vrParseOptions("[Graphics]\nAOQuality=off\nSunQuality=2048\nShadowDistance=200%\nAOMode=geometry",o);
  CHECK(g.quality(VrGraphics::Ao,1024)==0);
  CHECK(g.quality(VrGraphics::Sun,0)==2048);
  CHECK(g.index[VrGraphics::Mode]==1);
  CHECK_NEAR(g.distance(VrGraphics::SunDistance),2.f,1e-5);
  CHECK_NEAR(g.distance(VrGraphics::AoDistance),2.f,1e-5);
}

TEST_CASE(graphics_one_output_control_drives_world_and_headset) {
  VrOptions o;
  VrExtent size={2688,2880};
  CHECK(o.graphics.output(size).width==2688);
  CHECK(vrFormatOptions(o).find("RenderResolution")==std::string::npos);
  for (unsigned i=0;i<VrGraphics::entries[VrGraphics::Output].count;i++) {
    o.graphics.index[VrGraphics::Output]=i;
    auto eye=o.graphics.output(size);
    auto scene=VrGraphics::scene(size,size,eye);
    CHECK(eye.width==scene.width && eye.height==scene.height);
  }
  vrParseOptions("OutputResolution=125%\nRenderResolution=50%",o);
  auto eye=o.graphics.output(size);
  CHECK(eye.width==3360 && eye.height==3600);
  eye=o.graphics.output(size,{3200,3060});
  CHECK(eye.width==2856 && eye.height==3060);
  auto world=VrGraphics::scene(size,size,eye);
  CHECK(world.width==2856 && world.height==3060);
  vrParseOptions("OutputResolution=50%",o);
  eye=o.graphics.output(size);
  world=VrGraphics::scene({3840,2880},size,eye);
  CHECK(world.width==1920 && world.height==1440);
  CHECK(eye.width==1344 && eye.height==1440);
}

TEST_CASE(graphics_npc_budget_is_independent_of_sunlight) {
  VrOptions o;
  CHECK(o.graphics.actors()==-1);
  vrParseOptions("ActorShadows=Off\nSunQuality=512",o);
  CHECK(o.graphics.actors()==0);
  CHECK(o.graphics.quality(VrGraphics::Sun,0)==512);
  vrParseOptions("ActorShadows=4\nSunQuality=Off",o);
  CHECK(o.graphics.actors()==4);
  CHECK(o.graphics.quality(VrGraphics::Sun,2048)==0);
}

TEST_CASE(independent_ao_and_sun_ranges) {
  VrOptions o;
  vrParseOptions("ShadowDistance=150%",o);
  CHECK_NEAR(o.graphics.distance(VrGraphics::AoDistance),1.5f,1e-5);
  vrParseOptions("AODistance=50%\nShadowDistance=300%",o);
  VrOptions saved;
  vrParseOptions(vrFormatOptions(o),saved);
  CHECK_NEAR(saved.graphics.distance(VrGraphics::AoDistance),.5f,1e-5);
  CHECK_NEAR(saved.graphics.distance(VrGraphics::SunDistance),3.f,1e-5);
  vrParseOptions("ShadowDistance=75%\nAODistance=200%",o);
  CHECK_NEAR(o.graphics.distance(VrGraphics::AoDistance),2.f,1e-5);
  CHECK_NEAR(o.graphics.distance(VrGraphics::SunDistance),.8f,1e-5);
}

TEST_CASE(graphics_distances_in_ten_percentage_point_steps) {
  VrOptions o;
  for (auto k : {VrGraphics::AoDistance,VrGraphics::SunDistance}) {
    CHECK_NEAR(o.graphics.distance(k),1.f,1e-5);
    CHECK(VrGraphics::entries[k].count==26);
    for (unsigned i=0;i<26;i++) {
      o.graphics.index[k]=i;
      CHECK_NEAR(o.graphics.distance(k),.5f+.1f*i,1e-5);
      CHECK(std::string(VrGraphics::entries[k].names[i])==std::to_string(50+10*i)+"%");
    }
  }
  vrParseOptions("ShadowDistance=Launcher\nAODistance=75%",o);
  CHECK_NEAR(o.graphics.distance(VrGraphics::SunDistance),1.f,1e-5);
  CHECK_NEAR(o.graphics.distance(VrGraphics::AoDistance),.8f,1e-5);
}
