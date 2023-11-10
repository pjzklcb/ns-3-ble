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

#ifndef L2CAP_HEADER_H
#define L2CAP_HEADER_H

#include "ns3/header.h"

namespace ns3
{

/**
 * \ingroup ble
 *
 * Implements the L2CAP header
 */
class L2capHeader : public Header
{
  public:

    L2capHeader();
    ~L2capHeader() override;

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
     * \param channelId the Channel ID field
    */
    void SetChannelId(uint16_t channelId);
    /**
     * \return the Channel ID field
    */
    uint16_t GetChannelId() const;

    /**
     * \param length the length of the information payload
     */
    void SetLength(uint16_t length);
    /**
     * \return the length of the information payload
     */
    uint16_t GetLength() const;

  private:
    uint16_t m_length; //!< PDU Length field
    uint16_t m_channelId; //!< Channel ID field
};

} // namespace ns3

#endif /* L2CAP_HEADER_H */
