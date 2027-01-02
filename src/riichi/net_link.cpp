#include "riichi/net_link.h"

namespace riichi {

u8 NetLink::computeCrc8(u8 type, u8 length, const u8 *payload) {
  const auto feed = [](u8 crc, u8 byte) -> u8 {
    crc ^= byte;
    for (u8 bit = 0u; bit < 8u; ++bit) {
      if ((crc & 0x80u) != 0u) {
        crc = static_cast<u8>((static_cast<u32>(crc) << 1u) ^ 0x07u);
      } else {
        crc = static_cast<u8>(static_cast<u32>(crc) << 1u);
      }
    }
    return crc;
  };
  u8 crc = 0u;
  crc = feed(crc, type);
  crc = feed(crc, length);
  for (u8 i = 0u; i < length; ++i) {
    crc = feed(crc, payload[i]);
  }
  return crc;
}

void NetLink::encodeU16(u8 *dst, u16 v) {
  dst[0] = static_cast<u8>((v >> 8u) & 0xffu);
  dst[1] = static_cast<u8>(v & 0xffu);
}

void NetLink::encodeU32(u8 *dst, u32 v) {
  dst[0] = static_cast<u8>((v >> 24u) & 0xffu);
  dst[1] = static_cast<u8>((v >> 16u) & 0xffu);
  dst[2] = static_cast<u8>((v >> 8u) & 0xffu);
  dst[3] = static_cast<u8>(v & 0xffu);
}

u16 NetLink::decodeU16(const u8 *src) {
  return static_cast<u16>((static_cast<u16>(src[0]) << 8u) |
                          static_cast<u16>(src[1]));
}

u32 NetLink::decodeU32(const u8 *src) {
  return (static_cast<u32>(src[0]) << 24u) | (static_cast<u32>(src[1]) << 16u) |
         (static_cast<u32>(src[2]) << 8u) | static_cast<u32>(src[3]);
}

void NetLink::encodeAction(u8 *dst, const Action &act) {
  dst[0] = static_cast<u8>(act.type);
  dst[1] = act.tileId;
  dst[2] = act.meldTileA;
  dst[3] = act.meldTileB;
}

Action NetLink::decodeAction(const u8 *src) {
  Action a{};
  a.type = static_cast<ActionType>(src[0]);
  a.tileId = src[1];
  a.meldTileA = src[2];
  a.meldTileB = src[3];
  return a;
}

u16 NetLink::computeCrc16(const u8 *data, u16 len) {
  u16 crc = 0xffffu;
  for (u16 i = 0u; i < len; ++i) {
    crc = static_cast<u16>(crc ^ (static_cast<u16>(data[i]) << 8u));
    for (u8 bit = 0u; bit < 8u; ++bit) {
      if ((crc & 0x8000u) != 0u) {
        crc = static_cast<u16>((crc << 1u) ^ 0x1021u);
      } else {
        crc = static_cast<u16>(crc << 1u);
      }
    }
  }
  return crc;
}

void NetLink::attach(IByteTransport *transport) {
  m_transport = transport;
}

void NetLink::attachSnapBuffer(u8 *buf, u16 cap) {
  m_snapRxBuf = buf;
  m_snapRxCap = cap;
}

void NetLink::startDiscovery(u32 localRuleBits, u8 localLobbyFlags) {
  m_role = LinkRole::Probing;
  m_seatAssigned = false;
  m_relayEnabled = false;
  m_inMatch = false;
  m_localSeat = 0u;
  m_cabinetId = 0u;
  m_pendingSeat = 0xffu;
  m_connectedCount = 0u;
  m_humanMask = 0u;
  m_lobbyFlags = localLobbyFlags;
  m_seatMap = kIdentitySeatMap;
  m_lobbyRuleBits = localRuleBits;
  m_probeTicks = 0u;
  m_probeMatchIdx = 0u;
  m_headPollTicks = 0u;
  m_headPacketSeen = false;
  m_heardLiveMatch = false;
  m_suppressAutoPong = false;
  m_snapRxActive = false;
  m_snapRxExpectedLen = 0u;
  m_snapRxBytes = 0u;
  m_rxState = RxState::Sync0;
  m_rxPos = 0u;
  m_evHead = 0u;
  m_evTail = 0u;

  if (m_transport != nullptr) {
    m_transport->initHardware();
    m_transport->setRoute(CommRoute::ProbeIn);
    for (u8 i = 0u; i < 64u && m_transport->rxReady(); ++i) {
      (void)m_transport->readByte();
    }
    // transmit first byte of 4-byte head loopback probe (one byte at a time so
    // a 1-byte NEC uPD71051C RX register never overruns on instant loopback)
    writeBytesBlocking(&kProbeMagic[0], 1u);
  }
}

void NetLink::stop() {
  if (m_transport != nullptr) {
    m_transport->setRoute(CommRoute::Disabled);
  }
  m_role = LinkRole::None;
  m_seatAssigned = false;
  m_relayEnabled = false;
  m_inMatch = false;
  m_pendingSeat = 0xffu;
  m_connectedCount = 0u;
  m_humanMask = 0u;
  m_evHead = 0u;
  m_evTail = 0u;
}

void NetLink::writeBytesBlocking(const u8 *data, u8 len) {
  if (m_transport == nullptr) {
    return;
  }
  for (u8 i = 0u; i < len; ++i) {
    for (u16 spin = 0u; spin < 512u && !m_transport->txReady(); ++spin) {
    }
    m_transport->writeByte(data[i]);
  }
}

void NetLink::sendPacket(NetMsgType type, const u8 *payload, u8 len) {
  if (m_transport == nullptr || len > NetPacket::kMaxPayload) {
    return;
  }
  u8 frame[NetPacket::kMaxPayload + 5u]{};
  frame[0] = kSync0;
  frame[1] = kSync1;
  frame[2] = static_cast<u8>(type);
  frame[3] = len;
  for (u8 i = 0u; i < len; ++i) {
    frame[4u + i] = payload[i];
  }
  frame[4u + len] = computeCrc8(frame[2], len, payload);
  writeBytesBlocking(frame, static_cast<u8>(5u + len));
}

void NetLink::pushEvent(const NetEvent &ev) {
  const u8 next = static_cast<u8>((m_evHead + 1u) & (kEventCap - 1u));
  if (next == m_evTail) {
    return;
  }
  m_events[m_evHead] = ev;
  m_evHead = next;
}

bool NetLink::popEvent(NetEvent &out) {
  if (m_evHead == m_evTail) {
    return false;
  }
  out = m_events[m_evTail];
  m_evTail = static_cast<u8>((m_evTail + 1u) & (kEventCap - 1u));
  return true;
}

void NetLink::tickProbing(u32 localRuleBits, u8 localLobbyFlags) {
  // check for head loopback echo while also feeding framed parser (in case
  // head is already active and sending AssignId to us).
  u16 guard = 0u;
  while (m_transport->rxReady() && guard < 128u) {
    ++guard;
    const u8 b = m_transport->readByte();
    if (b == kProbeMagic[m_probeMatchIdx]) {
      ++m_probeMatchIdx;
      if (m_probeMatchIdx == 4u) {
        m_role = LinkRole::Head;
        m_seatAssigned = true;
        m_cabinetId = 0u;
        m_localSeat = 0u;
        m_connectedCount = 1u;
        m_humanMask = 0x01u;
        m_lobbyRuleBits = localRuleBits;
        m_lobbyFlags = localLobbyFlags;
        m_seatMap = kIdentitySeatMap;
        m_headPollTicks = 0u;
        m_rxState = RxState::Sync0;
        m_transport->setRoute(CommRoute::HeadOut);
        pushEvent(NetEvent{
            .type = NetEventType::LobbyUpdated,
            .humanMask = m_humanMask,
            .lobbyFlags = m_lobbyFlags,
            .ruleBits = m_lobbyRuleBits,
        });
        return;
      }
      // send next probe byte now that RX holding register was drained.
      writeBytesBlocking(&kProbeMagic[m_probeMatchIdx], 1u);
    } else {
      m_probeMatchIdx = (b == kProbeMagic[0]) ? 1u : 0u;
    }
    feedRxByte(b);
    if (m_role != LinkRole::Probing) {
      return;
    }
  }

  ++m_probeTicks;
  if (m_probeTicks == 4u && m_probeMatchIdx == 0u) {
    // retry first probe byte once in case of startup jitter.
    writeBytesBlocking(&kProbeMagic[0], 1u);
  } else if (m_probeTicks >= 10u) {
    m_role = LinkRole::Slave;
    m_probeMatchIdx = 0u;
    pushEvent(NetEvent{
        .type = NetEventType::LobbyUpdated,
        .humanMask = m_humanMask,
        .lobbyFlags = m_lobbyFlags,
        .ruleBits = m_lobbyRuleBits,
    });
  }
}

void NetLink::tickHeadLobby(u32 localRuleBits, u8 localLobbyFlags) {
  m_lobbyRuleBits = localRuleBits;
  m_lobbyFlags = localLobbyFlags;
  if (m_headPollTicks > 0u) {
    --m_headPollTicks;
    return;
  }
  if (m_connectedCount < kNumPlayers) {
    const u8 nextSeat = m_connectedCount;
    sendPacket(NetMsgType::AssignId, &nextSeat, 1u);
  } else {
    sendLobbyStatus(localRuleBits, localLobbyFlags);
  }
  m_headPollTicks = 12u;
}

void NetLink::tick(u32 localRuleBits, u8 localLobbyFlags) {
  if (m_transport == nullptr || m_role == LinkRole::None) {
    return;
  }
  if (m_role == LinkRole::Probing) {
    tickProbing(localRuleBits, localLobbyFlags);
    return;
  }
  drainRx();
  if (m_role == LinkRole::Head && !m_inMatch) {
    tickHeadLobby(localRuleBits, localLobbyFlags);
  }
}

void NetLink::drainRx() {
  u16 guard = 0u;
  while (m_transport != nullptr && m_transport->rxReady() && guard < 256u) {
    ++guard;
    feedRxByte(m_transport->readByte());
  }
}

void NetLink::feedRxByte(u8 b) {
  switch (m_rxState) {
  case RxState::Sync0:
    if (b == kSync0) {
      m_rxState = RxState::Sync1;
    }
    break;
  case RxState::Sync1:
    if (b == kSync1) {
      m_rxState = RxState::Type;
    } else if (b != kSync0) {
      m_rxState = RxState::Sync0;
    }
    break;
  case RxState::Type:
    if (b < static_cast<u8>(NetMsgType::AssignId) ||
        b > static_cast<u8>(NetMsgType::RejoinAck)) {
      m_rxState = RxState::Sync0;
    } else {
      m_rxPkt.type = static_cast<NetMsgType>(b);
      m_rxState = RxState::Len;
    }
    break;
  case RxState::Len:
    if (b > NetPacket::kMaxPayload) {
      m_rxState = RxState::Sync0;
    } else {
      m_rxPkt.length = b;
      m_rxPos = 0u;
      m_rxState = (b == 0u) ? RxState::Crc : RxState::Payload;
    }
    break;
  case RxState::Payload:
    m_rxPkt.payload[m_rxPos++] = b;
    if (m_rxPos >= m_rxPkt.length) {
      m_rxState = RxState::Crc;
    }
    break;
  case RxState::Crc: {
    const u8 expected =
        computeCrc8(static_cast<u8>(m_rxPkt.type), m_rxPkt.length,
                    m_rxPkt.payload.data());
    m_rxState = RxState::Sync0;
    if (b == expected) {
      handlePacket(m_rxPkt);
    }
    break;
  }
  }
}

void NetLink::handleAssignId(const NetPacket &pkt) {
  if (pkt.length != 1u || m_role == LinkRole::Head) {
    return;
  }
  const u8 seat = pkt.payload[0];
  if (seat == 0u || seat >= kNumPlayers) {
    return;
  }
  if (m_role == LinkRole::Probing) {
    m_role = LinkRole::Slave;
  }
  // ignore if we already locked a seat and opened relay (this AssignId is
  // intended for a downstream board).
  if (m_relayEnabled) {
    return;
  }
  if (!m_seatAssigned || m_pendingSeat == seat) {
    m_pendingSeat = seat;
    m_cabinetId = seat;
    m_localSeat = seat;
    m_seatAssigned = true;
    // reply upstream while keeping OUT disconnected until head confirms in
    // LobbyStatus.
    sendPacket(NetMsgType::AckId, &seat, 1u);
  }
}

void NetLink::handleAckId(const NetPacket &pkt) {
  if (pkt.length != 1u || m_role != LinkRole::Head || m_inMatch) {
    return;
  }
  const u8 seat = pkt.payload[0];
  if (seat != m_connectedCount || seat >= kNumPlayers) {
    return;
  }
  m_humanMask = static_cast<u8>(m_humanMask | (1u << seat));
  ++m_connectedCount;
  // immediately confirm to the newly assigned slave so it opens SlaveRelay.
  sendLobbyStatus(m_lobbyRuleBits, m_lobbyFlags);
  // poll for the next slave quickly on the following tick.
  m_headPollTicks = 2u;
  pushEvent(NetEvent{
      .type = NetEventType::LobbyUpdated,
      .humanMask = m_humanMask,
      .lobbyFlags = m_lobbyFlags,
      .ruleBits = m_lobbyRuleBits,
  });
}

void NetLink::handleLobbyStatus(const NetPacket &pkt) {
  if (pkt.length != 6u || m_role == LinkRole::Head) {
    return;
  }
  m_humanMask = pkt.payload[0];
  m_lobbyRuleBits = decodeU32(pkt.payload.data() + 1u);
  m_lobbyFlags = pkt.payload[5];
  u8 cnt = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if ((m_humanMask & (1u << s)) != 0u) {
      ++cnt;
    }
  }
  m_connectedCount = cnt;

  // once head confirms our assigned seat in humanMask, switch from ProbeIn
  // to SlaveRelay so downstream cabinets can now be discovered.
  if (m_seatAssigned && !m_relayEnabled &&
      ((m_humanMask & (1u << m_cabinetId)) != 0u)) {
    m_relayEnabled = true;
    m_pendingSeat = 0xffu;
    if (m_transport != nullptr) {
      m_transport->setRoute(CommRoute::SlaveRelay);
    }
  }
  pushEvent(NetEvent{
      .type = NetEventType::LobbyUpdated,
      .humanMask = m_humanMask,
      .lobbyFlags = m_lobbyFlags,
      .ruleBits = m_lobbyRuleBits,
  });
}

void NetLink::handleStartMatch(const NetPacket &pkt) {
  if (pkt.length != 10u || m_role == LinkRole::Head) {
    return;
  }
  m_humanMask = pkt.payload[0];
  m_lobbyRuleBits = decodeU32(pkt.payload.data() + 1u);
  const u32 seed = decodeU32(pkt.payload.data() + 5u);
  m_seatMap = pkt.payload[9];
  u8 cnt = 0u;
  for (u8 s = 0u; s < kNumPlayers; ++s) {
    if ((m_humanMask & (1u << s)) != 0u) {
      ++cnt;
    }
  }
  m_connectedCount = cnt;
  if (m_seatAssigned) {
    m_localSeat = seatForCabinet(m_seatMap, m_cabinetId);
  }
  if (m_seatAssigned && !m_relayEnabled &&
      ((m_humanMask & (1u << m_localSeat)) != 0u)) {
    m_relayEnabled = true;
    if (m_transport != nullptr) {
      m_transport->setRoute(CommRoute::SlaveRelay);
    }
  }
  m_inMatch = true;
  pushEvent(NetEvent{
      .type = NetEventType::StartMatch,
      .seat = m_localSeat,
      .humanMask = m_humanMask,
      .seatMap = m_seatMap,
      .ruleBits = m_lobbyRuleBits,
      .seed = seed,
  });
}

void NetLink::handleActionPacket(const NetPacket &pkt) {
  const bool toHead = (pkt.type == NetMsgType::SlaveTurnAct ||
                       pkt.type == NetMsgType::CallReply);
  if (pkt.length != 7u || (toHead ? (m_role != LinkRole::Head)
                                  : (m_role == LinkRole::Head))) {
    return;
  }
  NetEventType evType = NetEventType::ApplyAction;
  if (pkt.type == NetMsgType::SlaveTurnAct) {
    evType = NetEventType::SlaveTurnAct;
  } else if (pkt.type == NetMsgType::CallReply) {
    evType = NetEventType::CallReply;
  } else if (pkt.type == NetMsgType::ApplyCall) {
    evType = NetEventType::ApplyCall;
  }
  pushEvent(NetEvent{
      .type = evType,
      .seq = decodeU16(pkt.payload.data()),
      .seat = pkt.payload[2],
      .action = decodeAction(pkt.payload.data() + 3u),
  });
}

void NetLink::handleControlPacket(const NetPacket &pkt) {
  switch (pkt.type) {
  case NetMsgType::PollCall:
    if (pkt.length == 3u && m_role != LinkRole::Head && m_seatAssigned &&
        pkt.payload[2] == m_localSeat) {
      pushEvent(NetEvent{
          .type = NetEventType::PollCall,
          .seq = decodeU16(pkt.payload.data()),
          .seat = pkt.payload[2],
      });
    }
    break;
  case NetMsgType::AdvanceHand:
    if (pkt.length == 2u && m_role != LinkRole::Head) {
      pushEvent(NetEvent{
          .type = NetEventType::AdvanceHand,
          .seq = decodeU16(pkt.payload.data()),
      });
    }
    break;
  case NetMsgType::ReturnTitle:
    if (pkt.length == 0u && m_role != LinkRole::Head) {
      m_inMatch = false;
      pushEvent(NetEvent{.type = NetEventType::ReturnTitle});
    }
    break;
  case NetMsgType::Ping:
    if (pkt.length == 1u && m_role != LinkRole::Head && m_seatAssigned &&
        m_inMatch && pkt.payload[0] == m_localSeat &&
        isHumanSeat(m_localSeat) && !m_suppressAutoPong) {
      sendPacket(NetMsgType::Pong, &m_localSeat, 1u);
    }
    break;
  case NetMsgType::Pong:
    if (pkt.length == 1u && m_role == LinkRole::Head &&
        pkt.payload[0] < kNumPlayers) {
      pushEvent(NetEvent{.type = NetEventType::Pong, .seat = pkt.payload[0]});
    }
    break;
  case NetMsgType::SeatAiTakeover:
    if (pkt.length == 1u && m_role != LinkRole::Head &&
        pkt.payload[0] < kNumPlayers) {
      const u8 seat = pkt.payload[0];
      m_humanMask = static_cast<u8>(m_humanMask & ~(1u << seat));
      pushEvent(NetEvent{
          .type = NetEventType::SeatAiTakeover,
          .seat = seat,
          .humanMask = m_humanMask,
      });
    }
    break;
  case NetMsgType::SeatAutoMode:
    if (pkt.length == 2u && m_role != LinkRole::Head &&
        pkt.payload[0] < kNumPlayers) {
      pushEvent(NetEvent{
          .type = NetEventType::SeatAutoMode,
          .seat = pkt.payload[0],
          .extra = pkt.payload[1],
      });
    }
    break;
  case NetMsgType::SeatBack:
    if (pkt.length == 1u && m_role == LinkRole::Head &&
        pkt.payload[0] < kNumPlayers) {
      pushEvent(NetEvent{
          .type = NetEventType::SeatBack,
          .seat = pkt.payload[0],
      });
    }
    break;
  case NetMsgType::HostBeacon:
    if (pkt.length == 1u && m_role != LinkRole::Head) {
      if (m_role == LinkRole::Probing) {
        m_role = LinkRole::Slave;
      }
      if (!m_inMatch) {
        m_heardLiveMatch = true;
      }
      pushEvent(NetEvent{
          .type = NetEventType::HostBeacon,
          .extra = pkt.payload[0],
      });
    }
    break;
  case NetMsgType::PollResultReady:
    if (pkt.length == 4u && m_role != LinkRole::Head && m_seatAssigned) {
      pushEvent(NetEvent{
          .type = NetEventType::PollResultReady,
          .seq = decodeU16(pkt.payload.data()),
          .seat = pkt.payload[2],
          .humanMask = pkt.payload[3],
      });
    }
    break;
  case NetMsgType::ResultReadyReply:
    if (pkt.length == 3u && m_role == LinkRole::Head &&
        pkt.payload[2] < kNumPlayers) {
      pushEvent(NetEvent{
          .type = NetEventType::ResultReadyReply,
          .seq = decodeU16(pkt.payload.data()),
          .seat = pkt.payload[2],
      });
    }
    break;
  default:
    break;
  }
}

void NetLink::handleRejoinPacket(const NetPacket &pkt) {
  switch (pkt.type) {
  case NetMsgType::RejoinReq:
    if (pkt.length == 0u && m_role == LinkRole::Head && m_inMatch) {
      pushEvent(NetEvent{.type = NetEventType::RejoinReq});
    }
    break;
  case NetMsgType::RejoinAssign:
    if (pkt.length == 10u && m_role != LinkRole::Head && !m_inMatch) {
      if (m_role == LinkRole::Probing) {
        m_role = LinkRole::Slave;
      }
      const u8 cabId = pkt.payload[0];
      const u8 seatMap = pkt.payload[1];
      const u8 humanMask = pkt.payload[2];
      const u8 autoMask = pkt.payload[3];
      const u16 snapSeq = decodeU16(pkt.payload.data() + 4u);
      const u16 totalBytes = decodeU16(pkt.payload.data() + 6u);
      const u8 snapScreen = pkt.payload[8];
      const u8 readyMask = pkt.payload[9];
      if (cabId == 0u || cabId >= kNumPlayers || m_snapRxBuf == nullptr ||
          totalBytes == 0u || totalBytes > m_snapRxCap) {
        return;
      }
      m_cabinetId = cabId;
      m_seatMap = seatMap;
      m_humanMask = humanMask;
      m_localSeat = seatForCabinet(seatMap, cabId);
      m_seatAssigned = true;
      u8 cnt = 0u;
      for (u8 s = 0u; s < kNumPlayers; ++s) {
        if ((m_humanMask & (1u << s)) != 0u) {
          ++cnt;
        }
      }
      m_connectedCount = cnt;
      if (!m_relayEnabled) {
        m_relayEnabled = true;
        if (m_transport != nullptr) {
          m_transport->setRoute(CommRoute::SlaveRelay);
        }
      }
      m_snapRxActive = true;
      m_snapRxExpectedLen = totalBytes;
      m_snapRxBytes = 0u;
      m_snapRxSeq = snapSeq;
      m_snapRxAutoMask = autoMask;
      m_snapRxScreen = snapScreen;
      m_snapRxReadyMask = readyMask;
    }
    break;
  case NetMsgType::SnapChunk:
    if (pkt.length >= 3u && m_role != LinkRole::Head && !m_inMatch &&
        m_snapRxActive && m_snapRxBuf != nullptr) {
      const u16 offset = decodeU16(pkt.payload.data());
      const u8 chunkLen = static_cast<u8>(pkt.length - 2u);
      if (static_cast<u32>(offset) + static_cast<u32>(chunkLen) <=
          static_cast<u32>(m_snapRxExpectedLen)) {
        for (u8 i = 0u; i < chunkLen; ++i) {
          m_snapRxBuf[offset + i] = pkt.payload[2u + i];
        }
        const u16 end = static_cast<u16>(offset + chunkLen);
        if (end > m_snapRxBytes) {
          m_snapRxBytes = end;
        }
      }
    }
    break;
  case NetMsgType::SnapDone:
    if (pkt.length == 6u && m_role != LinkRole::Head && !m_inMatch &&
        m_snapRxActive && m_snapRxBuf != nullptr) {
      const u16 seq = decodeU16(pkt.payload.data());
      const u16 crc = decodeU16(pkt.payload.data() + 2u);
      const u8 snapScreen = pkt.payload[4];
      const u8 readyMask = pkt.payload[5];
      m_snapRxActive = false;
      if (seq == m_snapRxSeq && m_snapRxBytes >= m_snapRxExpectedLen &&
          computeCrc16(m_snapRxBuf, m_snapRxExpectedLen) == crc) {
        m_inMatch = true;
        m_heardLiveMatch = false;
        pushEvent(NetEvent{
            .type = NetEventType::SnapDone,
            .seq = seq,
            .seat = m_localSeat,
            .humanMask = m_humanMask,
            .lobbyFlags = m_snapRxAutoMask,
            .seatMap = m_seatMap,
            .extra = snapScreen,
            .ruleBits = static_cast<u32>(readyMask),
        });
      }
    }
    break;
  case NetMsgType::RejoinAck:
    if (pkt.length == 1u && m_role == LinkRole::Head && m_inMatch &&
        pkt.payload[0] < kNumPlayers) {
      pushEvent(NetEvent{
          .type = NetEventType::RejoinAck,
          .seat = pkt.payload[0],
      });
    }
    break;
  default:
    break;
  }
}

void NetLink::handlePacket(const NetPacket &pkt) {
  // track any head -> slave traffic so slaves detect host disconnects and
  // newly-booted cabinets in LinkLobby detect an in-progress match.
  if (m_role != LinkRole::Head) {
    const bool fromHead =
        (pkt.type == NetMsgType::LobbyStatus ||
         pkt.type == NetMsgType::StartMatch ||
         pkt.type == NetMsgType::ApplyAction ||
         pkt.type == NetMsgType::PollCall ||
         pkt.type == NetMsgType::ApplyCall ||
         pkt.type == NetMsgType::AdvanceHand ||
         pkt.type == NetMsgType::ReturnTitle ||
         pkt.type == NetMsgType::Ping ||
         pkt.type == NetMsgType::SeatAiTakeover ||
         pkt.type == NetMsgType::SeatAutoMode ||
         pkt.type == NetMsgType::HostBeacon ||
         pkt.type == NetMsgType::PollResultReady ||
         pkt.type == NetMsgType::RejoinAssign ||
         pkt.type == NetMsgType::SnapChunk ||
         pkt.type == NetMsgType::SnapDone);
    if (fromHead) {
      m_headPacketSeen = true;
      if (!m_inMatch && pkt.type != NetMsgType::LobbyStatus &&
          pkt.type != NetMsgType::AssignId &&
          pkt.type != NetMsgType::ReturnTitle) {
        if (m_role == LinkRole::Probing) {
          m_role = LinkRole::Slave;
        }
        m_heardLiveMatch = true;
      }
    }
  }

  switch (pkt.type) {
  case NetMsgType::AssignId:
    handleAssignId(pkt);
    break;
  case NetMsgType::AckId:
    handleAckId(pkt);
    break;
  case NetMsgType::LobbyStatus:
    handleLobbyStatus(pkt);
    break;
  case NetMsgType::StartMatch:
    handleStartMatch(pkt);
    break;
  case NetMsgType::SlaveTurnAct:
  case NetMsgType::ApplyAction:
  case NetMsgType::CallReply:
  case NetMsgType::ApplyCall:
    handleActionPacket(pkt);
    break;
  case NetMsgType::PollCall:
  case NetMsgType::AdvanceHand:
  case NetMsgType::ReturnTitle:
  case NetMsgType::Ping:
  case NetMsgType::Pong:
  case NetMsgType::SeatAiTakeover:
  case NetMsgType::SeatAutoMode:
  case NetMsgType::SeatBack:
  case NetMsgType::HostBeacon:
  case NetMsgType::PollResultReady:
  case NetMsgType::ResultReadyReply:
    handleControlPacket(pkt);
    break;
  case NetMsgType::RejoinReq:
  case NetMsgType::RejoinAssign:
  case NetMsgType::SnapChunk:
  case NetMsgType::SnapDone:
  case NetMsgType::RejoinAck:
    handleRejoinPacket(pkt);
    break;
  }
}

void NetLink::sendLobbyStatus(u32 ruleBits, u8 lobbyFlags) {
  m_lobbyRuleBits = ruleBits;
  m_lobbyFlags = lobbyFlags;
  u8 p[6]{};
  p[0] = m_humanMask;
  encodeU32(p + 1u, ruleBits);
  p[5] = lobbyFlags;
  sendPacket(NetMsgType::LobbyStatus, p, 6u);
}

void NetLink::sendStartMatch(u32 ruleBits, u32 seed, u8 seatMap) {
  m_seatMap = seatMap;
  u8 mappedMask = 0u;
  for (u8 cab = 0u; cab < m_connectedCount; ++cab) {
    const u8 seat = seatForCabinet(seatMap, cab);
    mappedMask = static_cast<u8>(mappedMask | (1u << seat));
  }
  m_humanMask = mappedMask;
  m_localSeat = seatForCabinet(seatMap, m_cabinetId);
  m_inMatch = true;
  u8 p[10]{};
  p[0] = m_humanMask;
  encodeU32(p + 1u, ruleBits);
  encodeU32(p + 5u, seed);
  p[9] = seatMap;
  sendPacket(NetMsgType::StartMatch, p, 10u);
}

void NetLink::sendApplyAction(u16 seq, u8 seat, const Action &act) {
  u8 p[7]{};
  encodeU16(p, seq);
  p[2] = seat;
  encodeAction(p + 3u, act);
  sendPacket(NetMsgType::ApplyAction, p, 7u);
}

void NetLink::sendPollCall(u16 seq, u8 seat) {
  u8 p[3]{};
  encodeU16(p, seq);
  p[2] = seat;
  sendPacket(NetMsgType::PollCall, p, 3u);
}

void NetLink::sendApplyCall(u16 seq, u8 seat, const Action &act) {
  u8 p[7]{};
  encodeU16(p, seq);
  p[2] = seat;
  encodeAction(p + 3u, act);
  sendPacket(NetMsgType::ApplyCall, p, 7u);
}

void NetLink::sendAdvanceHand(u16 seq) {
  u8 p[2]{};
  encodeU16(p, seq);
  sendPacket(NetMsgType::AdvanceHand, p, 2u);
}

void NetLink::sendReturnTitle() {
  m_inMatch = false;
  sendPacket(NetMsgType::ReturnTitle, nullptr, 0u);
}

void NetLink::sendPing(u8 seat) {
  if (seat >= kNumPlayers) {
    return;
  }
  sendPacket(NetMsgType::Ping, &seat, 1u);
}

void NetLink::sendSeatAiTakeover(u8 seat) {
  if (seat >= kNumPlayers) {
    return;
  }
  m_humanMask = static_cast<u8>(m_humanMask & ~(1u << seat));
  sendPacket(NetMsgType::SeatAiTakeover, &seat, 1u);
}

void NetLink::sendSeatAutoMode(u8 seat, bool autoDiscard) {
  if (seat >= kNumPlayers) {
    return;
  }
  u8 p[2]{seat, static_cast<u8>(autoDiscard ? 1u : 0u)};
  sendPacket(NetMsgType::SeatAutoMode, p, 2u);
}

void NetLink::sendHostBeacon(u8 autoDiscardMask) {
  sendPacket(NetMsgType::HostBeacon, &autoDiscardMask, 1u);
}

void NetLink::sendRejoinAssign(u8 cabId, u8 seatMap, u8 humanMask,
                               u8 autoDiscardMask, u16 snapSeq, u16 totalBytes,
                               u8 snapScreen, u8 readyMask) {
  u8 p[10]{};
  p[0] = cabId;
  p[1] = seatMap;
  p[2] = humanMask;
  p[3] = autoDiscardMask;
  encodeU16(p + 4u, snapSeq);
  encodeU16(p + 6u, totalBytes);
  p[8] = snapScreen;
  p[9] = readyMask;
  sendPacket(NetMsgType::RejoinAssign, p, 10u);
}

void NetLink::sendSnapChunk(u16 offset, const u8 *data, u8 len) {
  if (data == nullptr || len == 0u || len > 32u) {
    return;
  }
  u8 p[34]{};
  encodeU16(p, offset);
  for (u8 i = 0u; i < len; ++i) {
    p[2u + i] = data[i];
  }
  sendPacket(NetMsgType::SnapChunk, p, static_cast<u8>(2u + len));
}

void NetLink::sendSnapDone(u16 snapSeq, u16 crc16, u8 snapScreen,
                           u8 readyMask) {
  u8 p[6]{};
  encodeU16(p, snapSeq);
  encodeU16(p + 2u, crc16);
  p[4] = snapScreen;
  p[5] = readyMask;
  sendPacket(NetMsgType::SnapDone, p, 6u);
}

void NetLink::sendPollResultReady(u16 seq, u8 seat, u8 readyMask) {
  u8 p[4]{};
  encodeU16(p, seq);
  p[2] = seat;
  p[3] = readyMask;
  sendPacket(NetMsgType::PollResultReady, p, 4u);
}

void NetLink::sendSlaveTurnAct(u16 seq, u8 seat, const Action &act) {
  u8 p[7]{};
  encodeU16(p, seq);
  p[2] = seat;
  encodeAction(p + 3u, act);
  sendPacket(NetMsgType::SlaveTurnAct, p, 7u);
}

void NetLink::sendCallReply(u16 seq, u8 seat, const Action &act) {
  u8 p[7]{};
  encodeU16(p, seq);
  p[2] = seat;
  encodeAction(p + 3u, act);
  sendPacket(NetMsgType::CallReply, p, 7u);
}

void NetLink::sendResultReadyReply(u16 seq, u8 seat) {
  u8 p[3]{};
  encodeU16(p, seq);
  p[2] = seat;
  sendPacket(NetMsgType::ResultReadyReply, p, 3u);
}

void NetLink::sendSeatBack(u8 seat) {
  if (seat >= kNumPlayers) {
    return;
  }
  sendPacket(NetMsgType::SeatBack, &seat, 1u);
}

void NetLink::sendRejoinReq() {
  sendPacket(NetMsgType::RejoinReq, nullptr, 0u);
}

void NetLink::sendRejoinAck(u8 seat) {
  if (seat >= kNumPlayers) {
    return;
  }
  sendPacket(NetMsgType::RejoinAck, &seat, 1u);
}

} // namespace riichi
