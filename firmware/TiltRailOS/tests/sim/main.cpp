// Runs the firmware through scenarios, on a computer. See README.md.
//   build/sim_e2              lists the scenarios
//   build/sim_e2 recall       plays one
//   build/sim_e2 recall 7     plays it with other random numbers
#include "../../TiltRailOS.ino"
#include <unistd.h>
#include "player.h"
#include "test_device.h"
#include "test_games.h"
#include "test_lava.h"
#include "test_menus.h"
#include "test_music.h"
#include "test_online.h"
#include "test_power.h"
#include "test_rails.h"
#include "test_ship_mode.h"

int main(int argc, char** argv) {
  if (argc < 2 || !scenarios.count(argv[1])) {
    for (auto& scenario : scenarios) puts(scenario.first.c_str());
    return 2;
  }
  scenarioName = argv[1];
  if (argc > 2) world::rng.seed(atoi(argv[2]));
  if (getenv("SIM_OUT")) outDir = getenv("SIM_OUT");
  alarm(25 * 60);                             // a scenario that hangs ends here

  try {
    scenarios[scenarioName]();
  } catch (Sleep& sleep) {
    fail(sleep.motionWakes ? "it fell asleep (a movement wakes it)" : "it fell asleep (only USB wakes it)");
  } catch (Restart&) {
    fail("it restarted");
  }

  std::istringstream log(world::serialLog);
  for (std::string line; std::getline(log, line);) {
    if (line.find("Too long for the display") == 0) finding(line);
  }
  std::string texts;
  for (auto& text : drawnTexts) texts += text + "\n";
  saveText(scenarioName + "_texts.txt", texts);
  saveText(scenarioName + "_serial.txt", world::serialLog);
  printf("  %s: %d checks, %d failed, %d findings | %.1f min played, longest loop %.0f ms, LEDs up to %.2f A\n",
         scenarioName.c_str(), checks, failed, (int)findings.size(), world::us / 60e6, longestLoopUs / 1000.0, mostAmps);
  return failed || !findings.empty();
}
