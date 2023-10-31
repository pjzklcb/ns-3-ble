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

#ifndef BLE_LINK_LAYER_HEADER_H
#define BLE_LINK_LAYER_HEADER_H

#include "ns3/ble-access-address.h"
#include "ns3/header.h"

namespace ns3
{

/**
 * Physical Channel PDU type
 */
enum BlePhyChannelPduType
{
    ADVERTISING_PDU,
    DATA_PDU,
    ISOCHRONOUS_PDU
};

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
 * Implements the BLE Link Layer Header
 */
class BleLinkLayerHeader : public Header
{
  public:
    /**
     * Advertising Physical Channel PDU Type field
     */
    enum BleAdvPduType
    {
        ADV_IND,
        ADV_DIRECT_IND,
        ADV_NONCONN_IND,
        SCAN_REQ,
        // AUX_SCAN_REQ,  // Secondary advertising channel
        SCAN_RSP,
        CONNECT_IND,
        // AUX_CONNECT_REQ,
        ADV_SCAN_IND,
        ADV_EXT_IND,
        AUX_ADV_IND,
        // AUX_SCAN_RSP,
        // AUX_SYNC_IND,
        // AUX_CHAIN_IND,
        // AUX_SYNC_SUBEVENT_IND,
        // AUX_SYNC_SUBEVENT_RSP,
        AUX_CONNECT_RSP
    };

    /**
     * Data Physical Channel PDU LLID field
     */
    enum BleDataPduLlid
    {
        // 0b00 is reserved
        LL_DATA_PDU_CONTINUE = 0b01,
        LL_DATA_PDU_START,
        LL_CONTROL_PDU
    };

    BleLinkLayerHeader();
    /**
     * Construct a LL header of the given type
     *
     * \param type the LL Physical Channel PDU type
     */
    BleLinkLayerHeader(BlePhyChannelPduType type);
    ~BleLinkLayerHeader() override;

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

    /// Advertising Physical Channel PDU
    /**
     * Set the PDU Type field with the given type
     *
     * \param type the Advertising Physical Channel PDU Type
     */
    void SetPduType(BleAdvPduType type);
    /**
     * Set the Channel Selection bit
     *
     * \param chSel the channel selection algorithm indication
     */
    void SetChSel(bool chSel);
    /**
     * Set the Tx Address indication
     *
     * \param txAdd the Tx Address indication
     */
    void SetTxAdd(bool txAdd);
    /**
     * Set the Rx Address indication
     *
     * \param rxAdd the Rx Address indication
     */
    void SetRxAdd(bool rxAdd);

    /**
     * Return the PDU Type field
     *
     * \return the Advertising Physical Channel PDU Type
     */
    BleAdvPduType GetPduType() const;
    /**
     * Return the Channel Selection bit
     *
     * \return ChSel bit
     */
    bool GetChSel() const;
    /**
     * Return the Tx Address indication
     *
     * \return TxAdd bit
     */
    bool GetTxAdd() const;
    /**
     * Return the Rx Address indication
     *
     * \return RxAdd bit
     */
    bool GetRxAdd() const;

    /// Data Physical Channel PDU
    /**
     * Set the LLID field
     *
     * \param llid the LLID of the Data Phyiscal Channel PDU
     */
    void SetLLID(BleDataPduLlid llid);
    /**
     * Set the NESN field
     *
     * \param nesn the Next Expected Sequence Number
     */
    void SetNESN(bool nesn);
    /**
     * Set the SN field
     *
     * \param sn the Sequence Number
     */
    void SetSN(bool sn);
    /**
     * Set the MD field
     *
     * \param md the More Data
     */
    void SetMD(bool md);

    /**
     * Return the LLID field
     *
     * \return the LLID of the Data Phyiscal Channel PDU
     */
    BleDataPduLlid GetLLID() const;
    /**
     * Get Next Expected Sequence Number bit
     *
     * \return the Next Expected Sequence Number bit
     */
    bool GetNESN() const;
    /**
     * Get Sequence Number bit
     *
     * \return the Sequence Number bit
     */
    bool GetSN() const;
    /**
     * Get More Data bit
     *
     * \return the More Data bit
     */
    bool GetMD() const;

    /**
     * Set the Length field
     *
     * \param length the length of the payload
     */
    void SetLength(uint8_t length);
    /**
     * Return the Length field
     *
     * \return the length of the payload
     */
    uint8_t GetLength() const;

  private:
    BlePhyChannelPduType m_type; //!< Physical Channel PDU Type

    /// Advertising Physical Channel PDU
    BleAdvPduType m_pduType; //!< Advertising Physical Channel PDU Type
    bool m_advRfu;           //!< Reserved for future use
    bool m_chSel;            //!< Channel Selection Algorithm indication
    bool m_txAdd;            //!< Tx Device Address is public or random
    bool m_rxAdd;            //!< Rx Device Address is public or random

    /// Data Physical Channel PDU
    BleDataPduLlid m_llid; //!< LLID
    bool m_nesn;           //!< Next Expected Sequence Number
    bool m_sn;             //!< Sequence Number
    bool m_md;             //!< More Data
    bool m_cp;             //!< CTEInfo Present
    uint8_t m_dataRfu;     //!< 2 bits reserved for future use

    uint8_t m_length; //!< Length of the payload
};

/**
 * \ingroup ble
 *
 * Make BLE Access Address a header to add.
 */
class BleLLPacketHeader : public Header
{
  public:
    BleLLPacketHeader();
    BleLLPacketHeader(BleAccessAddress address);
    ~BleLLPacketHeader() override;

    static TypeId GetTypeId();

    TypeId GetInstanceTypeId() const override;
    void Print(std::ostream& os) const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;

    /**
     * Set the Access Address
     */
    void SetAccessAddress(BleAccessAddress address);
    /**
     * Return the Access Address
     */
    BleAccessAddress GetAccessAddress() const;

  private:
    BleAccessAddress m_address; //!< Access Address
};

}; // namespace ns3

#endif /* BLE_LINK_LAYER_HEADER_H */
