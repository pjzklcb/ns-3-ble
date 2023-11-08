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

#include "ll-control-header.h"

#include "ns3/log.h"

#include <list>
#include <tuple>

namespace ns3
{

/*****************************************
 *     LL_TERMINATE_IND PDU payload      *
 ****************************************/

NS_OBJECT_ENSURE_REGISTERED(LLTerminateIndHeader);

TypeId
LLTerminateIndHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::LLTerminateIndHeader")
                            .SetParent<Header>()
                            .SetGroupName("Ble")
                            .AddConstructor<LLTerminateIndHeader>();
    return tid;
}

TypeId
LLTerminateIndHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

LLTerminateIndHeader::LLTerminateIndHeader()
{
}

LLTerminateIndHeader::~LLTerminateIndHeader()
{
}

BleLLControlOpcode 
LLTerminateIndHeader::Opcode() const
{
    return LL_TERMINATE_IND;
}

void
LLTerminateIndHeader::SetErrorCode(LLTerminateIndHeader::ErrorCode code)
{
    m_errorCode = code;
}

LLTerminateIndHeader::ErrorCode
LLTerminateIndHeader::GetErrorCode() const
{
    return m_errorCode;
}

void
LLTerminateIndHeader::Print(std::ostream& os) const
{
    os << "LL_TERMINATE_IND PDU, error code = " << int(m_errorCode);
}

uint32_t
LLTerminateIndHeader::GetSerializedSize() const
{
    return 2;
}

void
LLTerminateIndHeader::Serialize(Buffer::Iterator start) const
{
    start.WriteU8(Opcode());
    start.WriteU8(m_errorCode);
}

uint32_t
LLTerminateIndHeader::Deserialize(Buffer::Iterator start)
{
    Buffer::Iterator i = start;
    
    // Check if the opcode is correct
    if (i.PeekU8() != Opcode())
    {
        return 0;
    }
    i.ReadU8();

    switch (i.ReadU8())
    {
    case 0x00:
        m_errorCode = SUCCESS;
        break;
    case 0x01:
        m_errorCode = UNKNOWN_HCI_COMMAND;
        break;
    case 0x02:
        m_errorCode = UNKNOWN_CONNECTION_IDENTIFIER;
        break;
    case 0x03:
        m_errorCode = HARDWARE_FAILURE;
        break;
    case 0x04:
        m_errorCode = PAGE_TIMEOUT;
        break;
    case 0x16:
        m_errorCode = CONNECTION_TERMINATED_BY_LOCAL_HOST;
        break;
    default:
        break;
    }

    return i.GetDistanceFrom(start);
}

} // namespace ns3
