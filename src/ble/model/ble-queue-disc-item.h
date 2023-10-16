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

#ifndef BLE_QUEUE_DISC_ITEM_H
#define BLE_QUEUE_DISC_ITEM_H

#include "ble-link-layer-header.h"

#include "ns3/ble-access-address.h"
#include "ns3/packet.h"
#include "ns3/queue-item.h"

namespace ns3
{

/**
 * \ingroup ble
 * \ingroup traffic-control
 *
 * BleQueueDiscItem is a subclass of QueueDiscItem which stores BLE packets.
 * Access Address and payload are kept separate to let the queue disc know the destination before
 * the header is added.
 */
class BleQueueDiscItem : public QueueDiscItem
{
  public:
    /**
     * \brief Create an BLE queue disc item containing an BLE packet.
     * \param p the packet included in the created item.
     * \param addr the destination Access Address
     * \param protocol the protocol number
     */
    BleQueueDiscItem(Ptr<Packet> p, const Address& addr);
    BleQueueDiscItem(Ptr<Packet> p, const Address& addr, uint16_t protocol);

    /** Destructor. */
    ~BleQueueDiscItem() override;

    // Delete default constructor, copy constructor and assignment operator to avoid misuse
    BleQueueDiscItem() = delete;
    BleQueueDiscItem(const BleQueueDiscItem&) = delete;
    BleQueueDiscItem& operator=(const BleQueueDiscItem&) = delete;

    /**
     * \return the correct packet size (payload plus Access Address).
     */
    uint32_t GetSize() const override;

    /**
     * \brief Inherited from the base class, but we do not have header in this case.
     */
    void AddHeader() override;

    /**
     * \brief Print the item contents.
     * \param os output stream in which the data should be printed.
     */
    void Print(std::ostream& os) const override;

    /**
     * \brief Inherited from the base class, but we cannot mark BLE packets
     * \return false
     */
    bool Mark() override;
};

} // namespace ns3

#endif /* BLE_QUEUE_DISC_ITEM_H */
