/*
 * Copyright (c) 2023
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Author: Pan Jinzhe <pjzklcb@gmail.com>
 */

#include "adv-header.h"

#include "ns3/address-utils.h"
#include "ns3/log.h"

#include <list>
#include <tuple>

namespace ns3
{

/*****************************************
 *            ADV_IND payload            *
 ****************************************/

NS_OBJECT_ENSURE_REGISTERED(AdvIndHeader);

TypeId
AdvIndHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::AdvIndHeader")
                            .SetParent<Header>()
                            .SetGroupName("Ble")
                            .AddConstructor<AdvIndHeader>();
    return tid;
}

TypeId
AdvIndHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

AdvIndHeader::AdvIndHeader()
{
}

AdvIndHeader::~AdvIndHeader()
{
}

void
AdvIndHeader::SetAdvA(Mac48Address address)
{
    m_advA = address;
}

Mac48Address
AdvIndHeader::GetAdvA() const
{
    return m_advA;
}

void 
AdvIndHeader::SetGeneralDiscMode(bool mode)
{
    m_flags.generalDiscMode = mode;
}

bool 
AdvIndHeader::GetGeneralDiscMode() const
{
    return m_flags.generalDiscMode;
}

void 
AdvIndHeader::SetLimitedDiscMode(bool mode)
{
    m_flags.limitedDiscMode = mode;
}

bool 
AdvIndHeader::GetLimitedDiscMode() const
{
    return m_flags.limitedDiscMode;
}

void
AdvIndHeader::SetTxPowerLevel(uint8_t powerLevel)
{
    m_txPowerLevel.powerLevel = powerLevel;
}

uint8_t
AdvIndHeader::GetTxPowerLevel() const
{
    return m_txPowerLevel.powerLevel;
}

void
AdvIndHeader::Print(std::ostream& os) const
{
    os << "ADV_IND, advertiser's MAC address = " << m_advA;
}

uint32_t
AdvIndHeader::GetSerializedSize() const
{
    return 6 + 3 + 3;
}

void
AdvIndHeader::Serialize(Buffer::Iterator start) const
{
    uint8_t val = 0;
    val |= m_flags.limitedDiscMode & 0x01;
    val |= (m_flags.generalDiscMode & 0x01) << 1;
    val |= (m_flags.brNotSupported & 0x01) << 2;
    val |= (m_flags.cSmltCapable & 0x01) << 3;
    val |= (m_flags.hSmltCapable & 0x01) << 4;

    WriteTo(start, m_advA, true);
    start.WriteU8(m_flags.length);
    start.WriteU8(m_flags.commonDataType);
    start.WriteU8(val);
    start.WriteU8(m_txPowerLevel.length);
    start.WriteU8(m_txPowerLevel.commonDataType);
    start.WriteU8(m_txPowerLevel.powerLevel);
}

uint32_t
AdvIndHeader::Deserialize(Buffer::Iterator start)
{
    Buffer::Iterator i = start;

    ReadFrom(i, m_advA, true);
    m_flags.length = i.ReadU8();
    m_flags.commonDataType = i.ReadU8();
    uint8_t ctrl = i.ReadU8();
    m_txPowerLevel.length = i.ReadU8();
    m_txPowerLevel.commonDataType = i.ReadU8();
    m_txPowerLevel.powerLevel = i.ReadU8();

    m_flags.limitedDiscMode = ctrl & 0x01;
    m_flags.generalDiscMode = (ctrl >> 1) & 0x01;
    m_flags.brNotSupported = (ctrl >> 2) & 0x01;
    m_flags.cSmltCapable = (ctrl >> 3) & 0x01;
    m_flags.hSmltCapable = (ctrl >> 4) & 0x01;

    return i.GetDistanceFrom(start);
}

/*****************************************
 *          CONNECT_IND payload          *
 ****************************************/

NS_OBJECT_ENSURE_REGISTERED(ConnectIndHeader);

TypeId
ConnectIndHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::ConnectIndHeader")
                            .SetParent<Header>()
                            .SetGroupName("Ble")
                            .AddConstructor<ConnectIndHeader>();
    return tid;
}

TypeId
ConnectIndHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

ConnectIndHeader::ConnectIndHeader()
{
}

ConnectIndHeader::~ConnectIndHeader()
{
}

void
ConnectIndHeader::SetInitA(Mac48Address address)
{
    m_initA = address;
}

Mac48Address
ConnectIndHeader::GetInitA() const
{
    return m_initA;
}

void
ConnectIndHeader::SetAdvA(Mac48Address address)
{
    m_advA = address;
}

Mac48Address
ConnectIndHeader::GetAdvA() const
{
    return m_advA;
}

void
ConnectIndHeader::SetAccessAddress(BleAccessAddress address)
{
    m_llData.accessAddr = address;
}

BleAccessAddress
ConnectIndHeader::GetAccessAddress() const
{
    return m_llData.accessAddr;
}

void
ConnectIndHeader::SetCrcInit(uint32_t crc)
{
    m_llData.crcInit = crc;
}

uint32_t
ConnectIndHeader::GetCrcInit() const
{
    return m_llData.crcInit;
}

void
ConnectIndHeader::SetWinSize(uint8_t winSize)
{
    m_llData.winSize = winSize;
}

uint8_t
ConnectIndHeader::GetWinSize() const
{
    return m_llData.winSize;
}

void
ConnectIndHeader::SetWinOffset(uint16_t winOffset)
{
    m_llData.winOffset = winOffset;
}

uint16_t
ConnectIndHeader::GetWinOffset() const
{
    return m_llData.winOffset;
}

void
ConnectIndHeader::SetInterval(uint16_t interval)
{
    m_llData.interval = interval;
}

uint16_t
ConnectIndHeader::GetInterval() const
{
    return m_llData.interval;
}

void
ConnectIndHeader::SetLatency(uint16_t latency)
{
    m_llData.latency = latency;
}

uint16_t
ConnectIndHeader::GetLatency() const
{
    return m_llData.latency;
}

void
ConnectIndHeader::SetTimeout(uint16_t timeout)
{
    m_llData.timeout = timeout;
}

uint16_t
ConnectIndHeader::GetTimeout() const
{
    return m_llData.timeout;
}

void
ConnectIndHeader::SetChM(uint64_t chM)
{
    m_llData.chM = chM;
}

uint64_t
ConnectIndHeader::GetChM() const
{
    return m_llData.chM;
}

void
ConnectIndHeader::SetHop(uint8_t hop)
{
    if (hop < 5 || hop > 16)
    {
        NS_ASSERT("HopIncrement should be random variable between 5 to 16!");
    }
    m_llData.hop = hop;
}

uint8_t
ConnectIndHeader::GetHop() const
{
    return m_llData.hop;
}

void
ConnectIndHeader::SetSCA(uint8_t sca)
{
    m_llData.sca = sca;
}

uint8_t
ConnectIndHeader::GetSCA() const
{
    return m_llData.sca;
}

void
ConnectIndHeader::Print(std::ostream& os) const
{
    os << "CONNECT_IND payload, InitA= " << m_initA << ", AdvA=" << m_advA
       << ", AA=" << m_llData.accessAddr;
}

uint32_t
ConnectIndHeader::GetSerializedSize() const
{
    return 6 + 6 + 22;
}

void
ConnectIndHeader::Serialize(Buffer::Iterator start) const
{
    uint8_t val = 0;
    val |= m_llData.hop & 0x1f;
    val |= (m_llData.sca & 0x07) << 5;

    WriteTo(start, m_initA, true);
    WriteTo(start, m_advA, true);
    WriteTo(start, m_llData.accessAddr);
    for (uint8_t idx = 0; idx < 3; idx++)
    {
        start.WriteU8((m_llData.crcInit >> (8 * idx)) & 0xff);
    }
    start.WriteU8(m_llData.winSize);
    start.WriteHtolsbU16(m_llData.winOffset);
    start.WriteHtolsbU16(m_llData.interval);
    start.WriteHtolsbU16(m_llData.latency);
    start.WriteHtolsbU16(m_llData.timeout);
    for (uint8_t idx = 0; idx < 5; idx++)
    {
        start.WriteU8((m_llData.chM >> (8 * idx)) & 0xff);
    }
    start.WriteU8(val);
}

uint32_t
ConnectIndHeader::Deserialize(Buffer::Iterator start)
{
    Buffer::Iterator i = start;

    ReadFrom(i, m_initA, true);
    ReadFrom(i, m_advA, true);
    ReadFrom(i, m_llData.accessAddr);
    for (uint8_t idx = 0; idx < 3; idx++)
    {
        m_llData.crcInit |= i.ReadU8() << (8 * idx);
    }
    m_llData.winSize = i.ReadU8();
    m_llData.winOffset = i.ReadLsbtohU16();
    m_llData.interval = i.ReadLsbtohU16();
    m_llData.latency = i.ReadLsbtohU16();
    m_llData.timeout = i.ReadLsbtohU16();
    for (uint8_t idx = 0; idx < 5; idx++)
    {
        uint64_t ctrl = i.ReadU8();
        m_llData.chM |= ctrl << (8 * idx);
    }
    uint8_t ctrl = i.ReadU8();
    m_llData.hop = ctrl & 0x1f;
    m_llData.sca = (ctrl >> 5) & 0x07;

    return i.GetDistanceFrom(start);
}

} // namespace ns3
