/*
 * Copyright (c) 2012 The Boeing Company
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
 * Author: Gary Pei <guangyu.pei@boeing.com>
 * Modified by Pan Jinzhe <pjzklcb@gmail.com>
 */

#ifndef BLE_SPECTRUM_SIGNAL_PARAMETERS_H
#define BLE_SPECTRUM_SIGNAL_PARAMETERS_H

#include "ble-air-interface-packet.h"

#include <ns3/event-id.h>
#include <ns3/spectrum-signal-parameters.h>

namespace ns3
{

/**
 * \ingroup BLE
 *
 * Signal parameters for BLE.
 */
struct BleSpectrumSignalParameters : public SpectrumSignalParameters
{
    // inherited from SpectrumSignalParameters
    Ptr<SpectrumSignalParameters> Copy() const override;
    /**
     * default constructor
     */
    BleSpectrumSignalParameters();
    ~BleSpectrumSignalParameters();
    /**
     * copy constructor
     */
    BleSpectrumSignalParameters(const BleSpectrumSignalParameters& p);
    /**
     * The packet burst being transmitted with this signal
     */

    void SetEvent(EventId event);
    void SetChannel(uint8_t channel);
    uint8_t GetChannel();
    void SetBer(double ber);
    double GetBer();
    EventId GetEvent();

    Ptr<BleAirInterfacePacket> aip;
    uint8_t m_channel;
    
    double m_ber;
    EventId m_event;
};

} // namespace ns3

#endif /* BLE_SPECTRUM_SIGNAL_PARAMETERS_H */
