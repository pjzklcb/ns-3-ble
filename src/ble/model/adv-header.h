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

#ifndef ADV_HEADER_H
#define ADV_HEADER_H

#include "ns3/ble-access-address.h"
#include "ns3/header.h"
#include "ns3/mac48-address.h"

namespace ns3
{

/**
 * \ingroup ble
 *
 * Implements the ADV_IND payload.
 */
class AdvIndHeader : public Header
{
  public:
    /**
     * Advertising Data (AD): Flags
     */
    struct Flags
    {
        uint8_t length{0x02};         //!< length of the AD data
        uint8_t commonDataType{0x01}; //!< common data type
        bool limitedDiscMode{0};      //!< LE Limited Discoverable Mode
        bool generalDiscMode{0};      //!< LE General Discoverable Mode
        bool brNotSupported{0};       //!< BR/EDR Not Supported
        bool cSmltCapable{1}; //!< Simultaneous LE and BR/EDR to Same Device Capable (Controller)
        bool hSmltCapable{1}; //!< Simultaneous LE and BR/EDR to Same Device Capable (Host)
    };

    /**
     * Advertising Data (AD): TX Power Level
     */
    struct TxPowerLevel
    {
        uint8_t length{0x02};         //!< length of the AD Data
        uint8_t commonDataType{0x0a}; //!< common data type
        uint8_t powerLevel{0};     //!< TX Power Level
    };

    AdvIndHeader();
    ~AdvIndHeader() override;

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
     * Set the AdvA field.
     *
     * \param address the MAC address of the advertiser
     */
    void SetAdvA(Mac48Address address);
    /**
     * Return the AdvA field.
     *
     * \return the MAC address of the advertiser
     */
    Mac48Address GetAdvA() const;

    /**
     * Set the General Discoverable Mode.
     *
     * \param mode the General Discoverable Mode flag
     */
    void SetGeneralDiscMode(bool mode);
    /**
     * Return the General Discoverable Mode
     *
     * \return the General Discoverable Mode flag
     */
    bool GetGeneralDiscMode() const;

    /**
     * Set the Limited Discoverable Mode.
     *
     * \param mode the Limited Discoverable Mode flag
     */
    void SetLimitedDiscMode(bool mode);
    /**
     * Return the Limited Discoverable Mode.
     *
     * \return the Limited Discoverable Mode flag
     */
    bool GetLimitedDiscMode() const;

    /**
     * Set the TX Power Level.
     *
     * \param powerLevel the TX Power Level
     */
    void SetTxPowerLevel(uint8_t powerLevel);
    /**
     * Return the TX Power Level.
     *
     * \return the TX Power Level
     */
    uint8_t GetTxPowerLevel() const;

  private:
    Mac48Address m_advA;         //!< AdvA field
    Flags m_flags;               //!< AdvData field - Flags AD
    TxPowerLevel m_txPowerLevel; //!< AdvData field - Tx Power Level AD
};

/**
 * \ingroup ble
 *
 * Implements the CONNECT_IND payload.
 */
class ConnectIndHeader : public Header
{
  public:
    /**
     * LLData field
     */
    struct LLData
    {
        BleAccessAddress accessAddr; //!< Access address of the link
        uint32_t crcInit{0};         //!< initial value for CRC calculation
        uint8_t winSize;             //!< txWindowSize = winSize * 1.25ms
        uint16_t winOffset{0};       //!< txWindowOffset = winOffset * 1.25ms
        uint16_t interval;           //!< connInterval = interval * 1.25ms
        uint16_t latency{0};         //!< connPeripheralLatency = latency
        uint16_t timeout{0xffff};    //!< connSupervisionTimeout = timeout * 10ms
        uint64_t chM{0}; //!< 1 for used channel with LSB bit for channel 0 (37-39 reserved)
        uint8_t hop;     //!< hopIncrement (random between 5 to 16)
        uint8_t sca{0};  //!< centralSCA determines Central's worst case sleep clock accuracy
    };

    ConnectIndHeader();
    ~ConnectIndHeader() override;

    static TypeId GetTypeId();

    TypeId GetInstanceTypeId() const override;
    void Print(std::ostream& os) const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;

    /**
     * Set the InitA field
     *
     * \param address the MAC address of the initiator
     */
    void SetInitA(Mac48Address address);
    /**
     * Return the InitA field
     *
     * \return the MAC address of the initiator
     */
    Mac48Address GetInitA() const;

    /**
     * Set the AdvA field
     *
     * \param address the MAC address of the advertiser
     */
    void SetAdvA(Mac48Address address);
    /**
     * Return the AdvA field
     *
     * \return the MAC address of the advertiser
     */
    Mac48Address GetAdvA() const;

    /**
     * \param address the Access address assigned to the link
     */
    void SetAccessAddress(BleAccessAddress address);
    /**
     * \return the Access address of the link
     */
    BleAccessAddress GetAccessAddress() const;
    /**
     * \param crc the initial value of CRC
     */
    void SetCrcInit(uint32_t crc);
    /**
     * \return the initial value of CRC
     */
    uint32_t GetCrcInit() const;
    /**
     * \param winSize txWindowSize = winSize * 1.25ms
     */
    void SetWinSize(uint8_t winSize);
    /**
     * \return txWindowSize = winSize * 1.25ms
     */
    uint8_t GetWinSize() const;
    /**
     * \param winOffset txWindowOffset = winOffset * 1.25ms
     */
    void SetWinOffset(uint16_t winOffset);
    /**
     * \return txWindowOffset = winOffset * 1.25ms
     */
    uint16_t GetWinOffset() const;
    /**
     * \param interval connInterval = interval * 1.25ms
     */
    void SetInterval(uint16_t interval);
    /**
     * \return connInterval = interval * 1.25ms
     */
    uint16_t GetInterval() const;
    /**
     * \param latency connPeripheralLatency = latency
     */
    void SetLatency(uint16_t latency);
    /**
     * \return connPeripheralLatency = latency
     */
    uint16_t GetLatency() const;
    /**
     * \param timeout connSupervisionTimeout = timeout * 10ms
     */
    void SetTimeout(uint16_t timeout);
    /**
     * \return connSupervisionTimeout = timeout * 10ms
     */
    uint16_t GetTimeout() const;
    /**
     * \param chM used channel map
     */
    void SetChM(uint64_t chM);
    /**
     * \return used channel map
     */
    uint64_t GetChM() const;
    /**
     * \param hop hop increment
     */
    void SetHop(uint8_t hop);
    /**
     * \return hop increment
     */
    uint8_t GetHop() const;
    /**
     * \param sca Central's worst case sleep clock accuracy
     */
    void SetSCA(uint8_t sca);
    /**
     * \return Central's worst case sleep clock accuracy
     */
    uint8_t GetSCA() const;

  private:
    Mac48Address m_initA; //!< InitA field
    Mac48Address m_advA;  //!< AdvA field
    LLData m_llData;      //!< LLData field
};

} // namespace ns3

#endif /* ADV_HEADER_H */
