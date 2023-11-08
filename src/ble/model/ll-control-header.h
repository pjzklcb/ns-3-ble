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

#ifndef LL_CONTROL_HEADER_H
#define LL_CONTROL_HEADER_H

#include "ns3/header.h"

namespace ns3
{

/**
 * LL Control PDU Opcode.
 */
enum BleLLControlOpcode : uint8_t
{
    LL_CONNECTION_UPDATE_IND = 0x00,
    LL_CHANNEL_MAP_IND,
    LL_TERMINATE_IND,
    LL_ENC_REQ,
    LL_ENC_RSP
    // TODO
};

/**
 * \ingroup ble
 *
 * Implements the LL_TERMINATE_IND PDU's payload.
 */
class LLTerminateIndHeader : public Header
{
  public:
    /**
     * Controller error code.
     */
    enum ErrorCode : uint8_t
    {
        SUCCESS = 0x00,
        UNKNOWN_HCI_COMMAND,
        UNKNOWN_CONNECTION_IDENTIFIER,
        HARDWARE_FAILURE,
        PAGE_TIMEOUT,
        CONNECTION_TERMINATED_BY_LOCAL_HOST = 0x16
    };

    LLTerminateIndHeader();
    ~LLTerminateIndHeader() override;

    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();

    TypeId GetInstanceTypeId() const override;
    void Print(std::ostream& os) const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;

    /**
     * The opcode field.
    */
    BleLLControlOpcode Opcode() const;
    /**
     * Set the ErrorCode field.
     *
     * \param code indicates why the connection is about to be terminated
     */
    void SetErrorCode(ErrorCode code);
    /**
     * Return the ErrorCode field.
     *
     * \return indicates why the connection is about to be terminated
     */
    ErrorCode GetErrorCode() const;

  private:
    ErrorCode m_errorCode; //!< ErrorCode field
};

} // namespace ns3

#endif /* LL_CONTROL_HEADER_H */
