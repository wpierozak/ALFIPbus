#include "AlfIPbus.h"
#include "logging.h"

bool AlfIPbus::s_running = false;

AlfIPbus::AlfIPbus(const AlfConfig& cfg)
  : m_cfg(cfg)
{
  ALF_LOG_INFO("Created ALF IPbus named {}", m_cfg.name);
}

AlfIPbus::~AlfIPbus()
{
  ALF_LOG_INFO("ALF IPbus {} shutting down", m_cfg.name);
  s_running = false;
}

void AlfIPbus::initLinks()
{
  // Only one link is supported currently
  
  for (size_t i = 0; i < m_cfg.links.size(); i++) {
    std::string serviceName = m_cfg.name + "/SERIAL_0/ENDPOINT_0/LINK_" + std::to_string(i) + "/SWT_SEQUENCE";
    ALF_LOG_DEBUG("Creating service {}", serviceName);
    m_swtLinks.emplace_back(serviceName, m_ioContext, m_cfg.links[i].address, m_cfg.links[i].rport, 0);
    m_swtLinks.back().setTimeout(std::chrono::milliseconds(m_cfg.timeout));
    ALF_LOG_INFO("Created service {}", serviceName);
  }
}

void AlfIPbus::startServer()
{
  s_running = true;
  DimServer::start(m_cfg.name.c_str());
  ALF_LOG_INFO("Running server...");
  mainLoop();
}

void AlfIPbus::stop(int)
{
  s_running = false;
}

void AlfIPbus::mainLoop()
{
  while (AlfIPbus::s_running) {
    usleep(100000);
  }
  for(auto& link: m_swtLinks){
    ALF_LOG_INFO("Terminating links...");
    link.terminate();
  }
}
