#pragma once
#ifndef CPS2_RIICHI_NET_LINK_H
#define CPS2_RIICHI_NET_LINK_H

#include "riichi/game_state.h"
#include "riichi/rules.h"
#include "riichi/types.h"

namespace riichi {

enum class CommRoute : u8 {
  Disabled = 0u,
  SlaveRelay = 1u,
  HeadOut = 2u,
  ProbeIn = 3u,
};

// CPS2 TOURNAMENT comm board (uPD71051C USART + PAL router)
struct IByteTransport {
  virtual void initHardware() = 0;
  virtual void setRoute(CommRoute mode) = 0;
  virtual bool txReady() = 0;
  virtual bool rxReady() = 0;
  virtual void writeByte(u8 b) = 0;
  virtual u8 readByte() = 0;

  IByteTransport(const IByteTransport &) = delete;
  IByteTransport &operator=(const IByteTransport &) = delete;
  IByteTransport(IByteTransport &&) = delete;
  IByteTransport &operator=(IByteTransport &&) = delete;

protected:
  IByteTransport() = default;
  ~IByteTransport() = default;
};

enum class LinkRole : u8 {
  None = 0u,
  Probing = 1u,
  Head = 2u,
  Slave = 3u,
};

enum class NetMsgType : u8 {
  AssignId = 0x01u,
  AckId = 0x02u,
  LobbyStatus = 0x03u,
  StartMatch = 0x04u,
  SlaveTurnAct = 0x05u,
  ApplyAction = 0x06u,
  PollCall = 0x07u,
  CallReply = 0x08u,
  ApplyCall = 0x09u,
  AdvanceHand = 0x0Au,
  ReturnTitle = 0x0Bu,
  Ping = 0x0Cu,
  Pong = 0x0Du,
  SeatAiTakeover = 0x0Eu,
  PollResultReady = 0x0Fu,
  ResultReadyReply = 0x10u,
  SeatAutoMode = 0x11u,
  SeatBack = 0x12u,
  HostBeacon = 0x13u,
  RejoinReq = 0x14u,
  RejoinAssign = 0x15u,
  SnapChunk = 0x16u,
  SnapDone = 0x17u,
  RejoinAck = 0x18u,
};

struct NetPacket {
  static constexpr u8 kMaxPayload = 36u;
  NetMsgType type = NetMsgType::AssignId;
  u8 length = 0u;
  Array<u8, kMaxPayload> payload{};
};

enum class NetEventType : u8 {
  None = 0u,
  LobbyUpdated = 1u,
  StartMatch = 2u,
  SlaveTurnAct = 3u,
  ApplyAction = 4u,
  PollCall = 5u,
  CallReply = 6u,
  ApplyCall = 7u,
  AdvanceHand = 8u,
  ReturnTitle = 9u,
  Pong = 10u,
  SeatAiTakeover = 11u,
  PollResultReady = 12u,
  ResultReadyReply = 13u,
  SeatAutoMode = 14u,
  SeatBack = 15u,
  HostBeacon = 16u,
  RejoinReq = 17u,
  SnapDone = 18u,
  RejoinAck = 19u,
};

struct NetEvent {
  NetEventType type = NetEventType::None;
  u16 seq = 0u;
  u8 seat = 0u;
  u8 humanMask = 0u;
  u8 lobbyFlags = 0u;
  u8 seatMap = 0xE4u;
  u8 extra = 0u; // autoMode flag / snapScreen / readyMask
  u32 ruleBits = 0u;
  u32 seed = 0u;
  Action action{};
};

// half-duplex framed link protocol for 2..4 daisy-chained CPS2 cabinets.
class NetLink {
public:
  static constexpr u8 kSync0 = 0xAAu;
  static constexpr u8 kSync1 = 0x55u;
  static constexpr u8 kProbeMagic[4] = {0x5Au, 0xA5u, 0x5Au, 0xC3u};
  static constexpr u8 kLobbyFlagRandomSeats = 0x01u;
  static constexpr u8 kIdentitySeatMap = 0xE4u;

  static constexpr u8 packSeatMap(u8 s0, u8 s1, u8 s2, u8 s3) {
    return static_cast<u8>((s0 & 3u) | ((s1 & 3u) << 2u) |
                           ((s2 & 3u) << 4u) | ((s3 & 3u) << 6u));
  }
  static constexpr u8 seatForCabinet(u8 seatMap, u8 cab) {
    return static_cast<u8>((seatMap >> (cab * 2u)) & 3u);
  }

  void attach(IByteTransport *transport);
  void attachSnapBuffer(u8 *buf, u16 cap);
  void startDiscovery(u32 localRuleBits, u8 localLobbyFlags = 0u);
  void stop();
  void tick(u32 localRuleBits, u8 localLobbyFlags = 0u);
  bool popEvent(NetEvent &out);

  void sendLobbyStatus(u32 ruleBits, u8 lobbyFlags = 0u);
  void sendStartMatch(u32 ruleBits, u32 seed,
                      u8 seatMap = kIdentitySeatMap);
  void sendApplyAction(u16 seq, u8 seat, const Action &act);
  void sendPollCall(u16 seq, u8 seat);
  void sendApplyCall(u16 seq, u8 seat, const Action &act);
  void sendAdvanceHand(u16 seq);
  void sendReturnTitle();
  void sendPing(u8 seat);
  void sendSeatAiTakeover(u8 seat);
  void sendSeatAutoMode(u8 seat, bool autoDiscard);
  void sendHostBeacon(u8 autoDiscardMask);
  void sendRejoinAssign(u8 cabId, u8 seatMap, u8 humanMask, u8 autoDiscardMask,
                        u16 snapSeq, u16 totalBytes, u8 snapScreen,
                        u8 readyMask);
  void sendSnapChunk(u16 offset, const u8 *data, u8 len);
  void sendSnapDone(u16 snapSeq, u16 crc16, u8 snapScreen, u8 readyMask);
  void sendPollResultReady(u16 seq, u8 seat, u8 readyMask);

  void sendSlaveTurnAct(u16 seq, u8 seat, const Action &act);
  void sendCallReply(u16 seq, u8 seat, const Action &act);
  void sendResultReadyReply(u16 seq, u8 seat);
  void sendSeatBack(u8 seat);
  void sendRejoinReq();
  void sendRejoinAck(u8 seat);

  bool consumeHeadPacketSeen() {
    const bool v = m_headPacketSeen;
    m_headPacketSeen = false;
    return v;
  }
  bool heardLiveMatchInLobby() const { return m_heardLiveMatch; }
  void setSuppressAutoPong(bool v) { m_suppressAutoPong = v; }
  static u16 computeCrc16(const u8 *data, u16 len);

  LinkRole role() const { return m_role; }
  bool isHead() const { return m_role == LinkRole::Head; }
  bool isSlave() const { return m_role == LinkRole::Slave; }
  bool hasSeat() const { return m_seatAssigned; }
  u8 localSeat() const { return m_localSeat; }
  u8 cabinetId() const { return m_cabinetId; }
  u8 connectedCount() const { return m_connectedCount; }
  u8 humanMask() const { return m_humanMask; }
  u32 lobbyRuleBits() const { return m_lobbyRuleBits; }
  u8 lobbyFlags() const { return m_lobbyFlags; }
  u8 seatMap() const { return m_seatMap; }
  bool isHumanSeat(u8 seat) const {
    return seat < kNumPlayers && ((m_humanMask & (1u << seat)) != 0u);
  }
  bool inMatch() const { return m_inMatch; }
  void setInMatch(bool v) { m_inMatch = v; }

  // CRC8 (poly 0x07) over type, length, and payload bytes.
  static u8 computeCrc8(u8 type, u8 length, const u8 *payload);

private:
  enum class RxState : u8 {
    Sync0 = 0u,
    Sync1 = 1u,
    Type = 2u,
    Len = 3u,
    Payload = 4u,
    Crc = 5u,
  };

  void sendPacket(NetMsgType type, const u8 *payload, u8 len);
  void writeBytesBlocking(const u8 *data, u8 len);
  void tickProbing(u32 localRuleBits, u8 localLobbyFlags);
  void tickHeadLobby(u32 localRuleBits, u8 localLobbyFlags);
  void drainRx();
  void feedRxByte(u8 b);
  void handlePacket(const NetPacket &pkt);
  void handleAssignId(const NetPacket &pkt);
  void handleAckId(const NetPacket &pkt);
  void handleLobbyStatus(const NetPacket &pkt);
  void handleStartMatch(const NetPacket &pkt);
  void handleActionPacket(const NetPacket &pkt);
  void handleControlPacket(const NetPacket &pkt);
  void handleRejoinPacket(const NetPacket &pkt);
  void pushEvent(const NetEvent &ev);

  static void encodeU16(u8 *dst, u16 v);
  static void encodeU32(u8 *dst, u32 v);
  static u16 decodeU16(const u8 *src);
  static u32 decodeU32(const u8 *src);
  static void encodeAction(u8 *dst, const Action &act);
  static Action decodeAction(const u8 *src);

  IByteTransport *m_transport = nullptr;
  LinkRole m_role = LinkRole::None;
  bool m_seatAssigned = false;
  bool m_relayEnabled = false;
  bool m_inMatch = false;

  u8 m_localSeat = 0u;
  u8 m_cabinetId = 0u;
  u8 m_pendingSeat = 0xffu;
  u8 m_connectedCount = 0u;
  u8 m_humanMask = 0u;
  u8 m_lobbyFlags = 0u;
  u8 m_seatMap = kIdentitySeatMap;
  u32 m_lobbyRuleBits = 0u;

  u16 m_probeTicks = 0u;
  u8 m_probeMatchIdx = 0u;
  u16 m_headPollTicks = 0u;
  bool m_headPacketSeen = false;
  bool m_heardLiveMatch = false;
  bool m_suppressAutoPong = false;

  u8 *m_snapRxBuf = nullptr;
  u16 m_snapRxCap = 0u;
  bool m_snapRxActive = false;
  u16 m_snapRxExpectedLen = 0u;
  u16 m_snapRxBytes = 0u;
  u16 m_snapRxSeq = 0u;
  u8 m_snapRxAutoMask = 0u;
  u8 m_snapRxScreen = 0u;
  u8 m_snapRxReadyMask = 0u;

  RxState m_rxState = RxState::Sync0;
  NetPacket m_rxPkt{};
  u8 m_rxPos = 0u;

  // event ring buffer (power of 2)
  static constexpr u8 kEventCap = 16u;
  Array<NetEvent, kEventCap> m_events{};
  u8 m_evHead = 0u;
  u8 m_evTail = 0u;
};

} // namespace riichi

#endif // CPS2_RIICHI_NET_LINK_H
