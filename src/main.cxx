#include "AlfConfig.h"
#include "AlfIPbus.h"
#include "AlfInfo.h"
#include "logging.h"

#include <csignal>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, const char** argv)
{
  std::signal(SIGINT, AlfIPbus::stop);

  AlfConfig cfg(argc, argv);

  logging::init(cfg.logFilename, cfg.verbose);

  {
    AlfIPbus alf(cfg);
    AlfInfo info("ALF_INFO");

    alf.initLinks();
    alf.startServer();
  }

  logging::sync();
  return 0;
}
