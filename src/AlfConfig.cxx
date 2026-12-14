#include "AlfConfig.h"

#include <CLI/CLI.hpp>

#include <cstdlib>

AlfConfig::Link::Link(const std::string& arg)
{
  size_t colonPos = arg.find(':');
  if (colonPos != std::string::npos) {
    address = arg.substr(0, colonPos);
    rport = std::stoi(arg.substr(colonPos + 1));
  } else {
    throw std::invalid_argument("Input string does not contain a colon.");
  }
}

AlfConfig::Link::operator std::string()
{
  return "addr: " + address + ", rport: " + std::to_string(rport);
}

AlfConfig::AlfConfig(int argc, const char** argv)
  : logFilename(""), timeout(2000), verbose(false)
{
  std::vector<std::string> linkArgs;

  CLI::App app{"ALF IPbus"};
  app.add_flag("-v,--verbose", verbose, "enable verbose mode");
  app.add_option("-n,--name", name, "set server name")->required();
  app.add_option("-l,--link", linkArgs,
                 "set the IP address and port for consecutive links (can be used multiple times).\n"
                 "Format: [IP address]:[Port number]")
    ->required();
  app.add_option("-f,--log_file", logFilename,
                 "specify file path for the NanoLog binary log file (defaults to alfipbus.log)")
    ->default_val("");
  app.add_option("-t,--timeout", timeout, "Set timeout [ms]")->default_val(2000);

  try {
    app.parse(argc, argv);
  } catch (const CLI::ParseError& e) {
    std::exit(app.exit(e));
  }

  for (const auto& arg : linkArgs)
    links.push_back(arg);

  std::cout << static_cast<std::string>(*this) << "\n";
}

AlfConfig::operator std::string()
{
  std::string result = "ALF IPbus\nNAME: " + name + "\n";
  for (size_t i = 0; i < links.size(); i++)
    result += "LINK_" + std::to_string(i) + ": " + static_cast<std::string>(links[i]) + "\n";
  return result;
}
