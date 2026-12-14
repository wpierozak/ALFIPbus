#include "IPbus/IPbusMaster.h"
#include "logging.h"

#include <cstdio>
#include <iostream>
#include <sstream>
#include <sys/socket.h>
namespace ipbus
{

IPbusMaster::IPbusMaster(asio::io_context& ioContext, std::string address, uint16_t lport, uint16_t rport) : m_ioContext(ioContext),
                                                                                                                    m_localPort(lport),
                                                                                                                    m_remotePort(rport),
                                                                                                                    m_ipAddress(address),
                                                                                                                    m_localEndpoint(asio::ip::udp::v4(), m_localPort),
                                                                                                                    m_remoteEndpoint(asio::ip::udp::endpoint(asio::ip::make_address(m_ipAddress), m_remotePort)),
                                                                                                                    m_socket(ioContext),
                                                                                                                    m_timer(ioContext)

{
  openSocket();
  intializeMutex(m_linkMutex);
  intializeMutex(m_receiveStatusMutex);
  checkStatus();
}

bool IPbusMaster::openSocket()
{
  ALF_LOG_DEBUG("Attempting to open socket...");
  m_socket.open(asio::ip::udp::v4());

  if (m_socket.is_open()) {
    ALF_LOG_INFO("Socket at %s:%u successfully opened", m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort));
    return true;
  } else {
    ALF_LOG_ERROR("Failed to open socket at %s:%u", m_ipAddress.c_str(), static_cast<unsigned>(m_localPort));
    return false;
  }
}

bool IPbusMaster::reopen()
{
  if (m_socket.is_open()) {
    m_socket.close();
  }
  return openSocket();
}

size_t IPbusMaster::receive(char* destBuffer, size_t maxSize)
{
  try {
    ALF_LOG_DEBUG("Synchronous receiving...");

    m_receivedSize = 0;
    m_error = asio::error::would_block;
    m_receiveStatus = ReceiveStatus::Wait;

    m_socket.async_receive_from(
      asio::buffer(destBuffer, maxSize), m_remoteEndpoint,
      [this](const asio::error_code& ec, std::size_t length) { handleReceive(ec, length); });

    m_timer.expires_after(m_timeout);
    m_timer.async_wait([this](const asio::error_code&) { handleDeadline(); });

    int counter = 0;

    do {
      m_ioContext.run_one();
      counter++;
    } while (m_receiveStatus == ReceiveStatus::Wait);

    m_socket.cancel();
    while (m_ioContext.run_one() != 0) {
      counter++;
    }

    ALF_LOG_DEBUG("IO context called %d times", counter);
    m_ioContext.restart();

    return m_receivedSize;

  } catch (const asio::system_error& e) {
    ALF_LOG_ERROR("Receive error: %s", e.what());
    return 0;
  } catch (const std::exception& e) {
    ALF_LOG_ERROR("Error during receive operation: %s", e.what());
    return 0;
  } catch (...) {
    ALF_LOG_ERROR("An unknown error occurred during receive operation.");
    return 0;
  }
  return 0;
}

void IPbusMaster::handleReceive(const asio::error_code& ec, std::size_t length)
{
  pthread_mutex_lock(&m_receiveStatusMutex);
  if (m_receiveStatus == ReceiveStatus::Wait)
  {
    ALF_LOG_DEBUG("Message received: %zu bytes", length);

    m_error = ec;
    m_receivedSize = length;

    m_timer.cancel();
    m_receiveStatus = ReceiveStatus::Received;
  }
  pthread_mutex_unlock(&m_receiveStatusMutex);
}

void IPbusMaster::handleDeadline()
{
  pthread_mutex_lock(&m_receiveStatusMutex);

  if (m_receiveStatus == ReceiveStatus::Wait) {
    ALF_LOG_ERROR("Request has timed out");

    m_receiveStatus = ReceiveStatus::Expired;
    m_isAvailable = false;
    //m_socket.cancel();
  }

  m_timer.expires_at(std::chrono::steady_clock::time_point::max());
  //m_timer.async_wait([this](const asio::error_code&) { handleDeadline(); });

  pthread_mutex_unlock(&m_receiveStatusMutex);
}

bool IPbusMaster::checkStatus()
{
  pthread_mutex_lock(&m_linkMutex);
  reopen();

  m_isStatusCheckInProgress = true;
  m_isAvailable = false;

  try {
    ALF_LOG_INFO("Checking status of device at %s:%u", m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort));

    m_socket.send_to(asio::buffer(&m_status, sizeof(m_status)), m_remoteEndpoint);
    size_t bytes = receive((char*)&m_statusRespone, sizeof(m_statusRespone));

    if (m_error) {
      std::string errMsg = m_error.message();
      ALF_LOG_ERROR("%s", errMsg.c_str());
    } else if (m_receiveStatus == ReceiveStatus::Expired) {
      ALF_LOG_ERROR("Status packet has not been received");
    } else if (bytes != sizeof(m_status)) {
      ALF_LOG_ERROR("Status packet is invalid - received %zu (expected %zu)", bytes, sizeof(m_status));
    } else if (m_statusRespone.header != m_status.header) {
      ALF_LOG_ERROR("Received unexpected packet");
    } else {
      ALF_LOG_INFO("Device at %s:%u is available.", m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort));
      m_isAvailable = true;
    }

  } catch (const std::exception& e) {
    ALF_LOG_ERROR("Failed to check status of device at %s:%u: %s", m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort), e.what());
    m_isAvailable = false;
  }

  m_isStatusCheckInProgress = false;
  RETURN_AND_RELEASE(m_linkMutex, m_isAvailable);
}

bool IPbusMaster::transceive(IPbusRequest& request, IPbusResponse& response)
{
  ALF_LOG_DEBUG("Transceiving...");
  if (m_isAvailable == false) {
    ALF_LOG_ERROR("Transceive: device at %s:%u is not available", m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort));
    return false;
  }

  pthread_mutex_lock(&m_linkMutex);

  if (request.getSize() <= 1) {
    ALF_LOG_DEBUG("Transceive: empty request");
    RETURN_AND_RELEASE(m_linkMutex, true);
  }

  size_t send_bytes = 0;

  try {
    send_bytes = m_socket.send_to(asio::buffer((char*)request.getBuffer(), request.getSize() * wordSize), m_remoteEndpoint);
  } catch (const std::exception& e) {
    ALF_LOG_ERROR("Transceive: sending packet to %s:%u failed: %s", m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort), e.what());
    RETURN_AND_RELEASE(m_linkMutex, false);
  }
  ALF_LOG_DEBUG("Transceive: Sent %zu bytes", send_bytes);
  if (send_bytes < request.getSize() * wordSize) {
    ALF_LOG_ERROR("Transceive: Sending packet to %s:%u failed: %zu bytes were sent instead of %zu",
                  m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort), send_bytes,
                  static_cast<size_t>(request.getSize()) * wordSize);
    RETURN_AND_RELEASE(m_linkMutex, false);
  }

  response.reset();
  size_t bytes_recevied = receive((char*)response.getBuffer(), maxPacket * wordSize);

  if (m_receiveStatus == ReceiveStatus::Expired) {
    RETURN_AND_RELEASE(m_linkMutex, false);
  }

  if (bytes_recevied == 64 && response[0] == m_status.header) {
    bytes_recevied = receive((char*)response.getBuffer(), maxPacket * wordSize);
  }

  if (bytes_recevied == 0) {
    ALF_LOG_ERROR("Transceive: Empty response from %s:%u", m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort));
    RETURN_AND_RELEASE(m_linkMutex, false);
  } else if (bytes_recevied / wordSize > request.getExpectedResponseSize() || bytes_recevied % wordSize > 0) {
    ALF_LOG_ERROR("Transceive: Incorrect response from %s:%u: received %zu bytes instead of %zu",
                  m_ipAddress.c_str(), static_cast<unsigned>(m_remotePort), bytes_recevied,
                  static_cast<size_t>(request.getSize()) * wordSize);
    RETURN_AND_RELEASE(m_linkMutex, false);
  } else if (response[0] != request[0]) {
    ALF_LOG_ERROR("Transceive: Invalid incoming packet header");
    RETURN_AND_RELEASE(m_linkMutex, false);
  } else {
    response.setSize(bytes_recevied / wordSize);

    ALF_LOG_DEBUG("Transceive: Processing response");
    bool result = processResponse(request, response);

    if (!result) {
      ALF_LOG_ERROR("Transceive: Failed to process response");

      char hexBuf[16];
      std::string reqString = "Request:\n";
      for (int i = 0; i < request.getSize(); i++) {
        std::snprintf(hexBuf, sizeof(hexBuf), "%08x\n", static_cast<unsigned>(request[i]));
        reqString += hexBuf;
      }

      ALF_LOG_DEBUG("%s", reqString.c_str());

      std::string resString = "Response:\n";
      for (int i = 0; i < response.getSize(); i++) {
        std::snprintf(hexBuf, sizeof(hexBuf), "%08x\n", static_cast<unsigned>(response[i]));
        resString += hexBuf;
      }

      ALF_LOG_DEBUG("%s", resString.c_str());
    } else {
      ALF_LOG_DEBUG("Transceive: Response processed successfully");
    }

    RETURN_AND_RELEASE(m_linkMutex, result);
  }
  RETURN_AND_RELEASE(m_linkMutex, false);
}

bool IPbusMaster::processResponse(IPbusRequest& request, IPbusResponse& response)
{
  uint16_t idxRequest = 1;
  uint16_t idxResponse = 1;

  for (uint16_t idx = 0; idx < request.getTransactionNumber(); idx++) {
    TransactionHeader* headerRequest = (TransactionHeader*)request.getBuffer() + (idxRequest++);
    TransactionHeader* headerResponse = (TransactionHeader*)response.getBuffer() + (idxResponse++);

    if (headerResponse->protocolVersion != 2 || headerResponse->transactionID != idx ||
        headerResponse->typeID != headerRequest->typeID) {

      ALF_LOG_ERROR("Unexpected header for transaction %u: got %08x, expected %08x",
                    static_cast<unsigned>(idx),
                    static_cast<unsigned>(*reinterpret_cast<uint32_t*>(headerResponse)),
                    static_cast<unsigned>(*reinterpret_cast<uint32_t*>(headerRequest)));

      return false;
    }

    if (headerResponse->words > 0) {
      switch (headerResponse->typeID) {
        case enums::transactions::Read:
        case enums::transactions::NonIncrementingRead:
        case enums::transactions::ConfigurationRead: {
          if (headerResponse->words != headerRequest->words) {
            ALF_LOG_ERROR("Read transaction failed: expected %u words, received: %u",
                          static_cast<unsigned>(headerRequest->words),
                          static_cast<unsigned>(headerResponse->words));
            return false;
          } else {
            if (request.getDataOut(idx) != nullptr) {
              memcpy(request.getDataOut(idx), headerResponse + 1, headerResponse->words * wordSize);
            }
            idxResponse += headerResponse->words;
            idxRequest += 1;
          }
        } break;

        case enums::transactions::RMWbits: {
          if (headerResponse->words != 1) {
            ALF_LOG_ERROR("RMWbits transaction no %u failed", static_cast<unsigned>(idx));
            return false;
          }
          if (request.getDataOut(idx) != nullptr) {
            memcpy(request.getDataOut(idx), response.getBuffer() + idxResponse, wordSize);
            idxResponse++;
            idxRequest += 3;
          }
        } break;
        case enums::transactions::RMWsum: {
          if (headerResponse->words != 1) {
            ALF_LOG_ERROR("RMWsum transaction no %u failed", static_cast<unsigned>(idx));
            return false;
          }
          if (request.getDataOut(idx) != nullptr) {
            memcpy(request.getDataOut(idx), response.getBuffer() + idxResponse, wordSize);
            idxResponse++;
            idxRequest += 2;
          }
        } break;

        case enums::transactions::Write:
        case enums::transactions::NonIncrementingWrite:
        case enums::transactions::ConfigurationWrite:
          idxRequest += headerRequest->words + 1;
          break;

        default:
          ALF_LOG_ERROR("Unknown transaction type: response cannot be processed");
          return false;
      }
    }

    if (headerResponse->infoCode != 0) {
      std::string message = headerResponse->infoCodeString();
      ALF_LOG_ERROR("Transaction response error: %s", message.c_str());
      return false;
    }
  }

  return true;
}

void IPbusMaster::intializeMutex(pthread_mutex_t& mutex)
{
  pthread_mutex_init(&mutex, NULL);
}

void IPbusMaster::setTimeout(std::chrono::milliseconds timeout)
{
  m_timeout = timeout;
}

std::chrono::milliseconds IPbusMaster::getTimeout() const
{
  return m_timeout;
}

} // namespace ipbus
