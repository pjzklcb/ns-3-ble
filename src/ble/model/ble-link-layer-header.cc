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

#include "ble-link-layer-header.h"

#include "ns3/address-utils.h"
#include "ns3/log.h"

#include <list>
#include <tuple>

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(BleLinkLayerHeader);

TypeId
BleLinkLayerHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::BleLinkLayerHeader")
                            .SetParent<Header>()
                            .SetGroupName("BLE")
                            .AddConstructor<BleLinkLayerHeader>();
    return tid;
}

TypeId
BleLinkLayerHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

BleLinkLayerHeader::BleLinkLayerHeader()
    : m_advRfu(0),
      m_chSel(0),
      m_txAdd(0),
      m_rxAdd(0),
      m_nesn(0),
      m_sn(0),
      m_md(0),
      m_cp(0),
      m_dataRfu(0)
{
}

BleLinkLayerHeader::BleLinkLayerHeader(BlePhyChannelPduType type)
    : BleLinkLayerHeader()
{
    m_type = type;
}

BleLinkLayerHeader::~BleLinkLayerHeader()
{
}

/// Advertising Physical Channel PDU
void
BleLinkLayerHeader::SetPduType(BleAdvPduType type)
{
    m_pduType = type;
}

void
BleLinkLayerHeader::SetChSel(bool chSel)
{
    m_chSel = chSel;
}

void
BleLinkLayerHeader::SetTxAdd(bool txAdd)
{
    m_txAdd = txAdd;
}

void
BleLinkLayerHeader::SetRxAdd(bool rxAdd)
{
    m_rxAdd = rxAdd;
}

BleLinkLayerHeader::BleAdvPduType
BleLinkLayerHeader::GetPduType() const
{
    return m_pduType;
}

bool
BleLinkLayerHeader::GetChSel() const
{
    return m_chSel;
}

bool
BleLinkLayerHeader::GetTxAdd() const
{
    return m_txAdd;
}

bool
BleLinkLayerHeader::GetRxAdd() const
{
    return m_rxAdd;
}

/// Data Physical Channel PDU
void
BleLinkLayerHeader::SetLLID(BleDataPduLlid llid)
{
    m_llid = llid;
}

void
BleLinkLayerHeader::SetNESN(bool nesn)
{
    m_nesn = nesn;
}

void
BleLinkLayerHeader::SetSN(bool sn)
{
    m_sn = sn;
}

void
BleLinkLayerHeader::SetMD(bool md)
{
    m_md = md;
}

bool
BleLinkLayerHeader::GetMD() const
{
    return m_md;
}

BleLinkLayerHeader::BleDataPduLlid
BleLinkLayerHeader::GetLLID() const
{
    return m_llid;
}

bool
BleLinkLayerHeader::GetNESN() const
{
    return m_nesn;
}

bool
BleLinkLayerHeader::GetSN() const
{
    return m_sn;
}

void
BleLinkLayerHeader::SetLength(uint8_t length)
{
    m_length = length;
}

uint8_t
BleLinkLayerHeader::GetLength() const
{
    return m_length;
}

void
BleLinkLayerHeader::Print(std::ostream& os) const
{
    os << "PhyCh PDU Type = " << m_type << ", Length = " << int(m_length);
}

uint32_t
BleLinkLayerHeader::GetSerializedSize() const
{
    return 2;
}

void
BleLinkLayerHeader::Serialize(Buffer::Iterator start) const
{
    uint8_t val = 0;
    if (m_type == ADVERTISING_PDU)
    {
        val |= m_pduType & 0x0f;
        val |= (m_advRfu & 0x01) << 4;
        val |= (m_chSel & 0x01) << 5;
        val |= (m_txAdd & 0x01) << 6;
        val |= (m_rxAdd & 0x01) << 7;
    }
    else if (m_type == DATA_PDU)
    {
        val |= m_llid & 0x03;
        val |= (m_nesn & 0x01) << 2;
        val |= (m_sn & 0x01) << 3;
        val |= (m_md & 0x01) << 4;
        val |= (m_cp & 0x01) << 5;
        val |= (m_dataRfu & 0x03) << 6;
    }
    else
    {
        NS_ABORT_MSG("Unsupported physical channel PDU type!");
    }

    start.WriteU8(val);
    start.WriteU8(m_length);
}

uint32_t
BleLinkLayerHeader::Deserialize(Buffer::Iterator start)
{
    Buffer::Iterator i = start;

    uint8_t ctrl = i.ReadU8();
    if (m_type == ADVERTISING_PDU)
    {
        m_pduType = BleAdvPduType(ctrl & 0x0f);
        m_advRfu = (ctrl >> 4) & 0x01;
        m_chSel = (ctrl >> 5) & 0x01;
        m_txAdd = (ctrl >> 6) & 0x01;
        m_rxAdd = (ctrl >> 7) & 0x01;
    }
    else if (m_type == DATA_PDU)
    {
        m_llid = BleDataPduLlid(ctrl & 0x03);
        m_nesn = (ctrl >> 2) & 0x01;
        m_sn = (ctrl >> 3) & 0x01;
        m_md = (ctrl >> 4) & 0x01;
        m_cp = (ctrl >> 5) & 0x01;
        m_dataRfu = (ctrl >> 6) & 0x03;
    }
    else
    {
        NS_ABORT_MSG("Unsupported Physical Channel PDU type!");
    }

    m_length = i.ReadU8();

    return i.GetDistanceFrom(start);
}

/**
 * BLE LL Packet Header
 */

NS_OBJECT_ENSURE_REGISTERED(BleLLPacketHeader);

TypeId
BleLLPacketHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::BleLLPacketHeader")
                            .SetParent<Header>()
                            .SetGroupName("BLE")
                            .AddConstructor<BleLLPacketHeader>();
    return tid;
}

TypeId
BleLLPacketHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

BleLLPacketHeader::BleLLPacketHeader()
{
}

BleLLPacketHeader::BleLLPacketHeader(BleAccessAddress address)
    : m_address(address)
{
}

BleLLPacketHeader::~BleLLPacketHeader()
{
}

void
BleLLPacketHeader::SetAccessAddress(BleAccessAddress address)
{
    m_address = address;
}

BleAccessAddress
BleLLPacketHeader::GetAccessAddress() const
{
    return m_address;
}

void
BleLLPacketHeader::Print(std::ostream& os) const
{
    os << "Access Address= " << m_address;
}

uint32_t
BleLLPacketHeader::GetSerializedSize() const
{
    return 4;
}

void
BleLLPacketHeader::Serialize(Buffer::Iterator start) const
{
    WriteTo(start, m_address);
}

uint32_t
BleLLPacketHeader::Deserialize(Buffer::Iterator start)
{
    ReadFrom(start, m_address);
    return 4;
}

} // namespace ns3
