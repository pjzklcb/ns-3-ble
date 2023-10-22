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
#include "ble-spectrum-signal-parameters.h"

#include "ns3/antenna-model.h"
#include "ns3/spectrum-phy.h"
#include "ns3/spectrum-value.h"
#include <ns3/log.h>
#include <ns3/packet.h>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BleSpectrumSignalParameters");

BleSpectrumSignalParameters::BleSpectrumSignalParameters()
{
    NS_LOG_FUNCTION(this);
}

BleSpectrumSignalParameters::BleSpectrumSignalParameters(const BleSpectrumSignalParameters& p)
    : SpectrumSignalParameters(p)
{
    NS_LOG_FUNCTION(this << &p);
    aip = p.aip->Copy();
    m_channel = p.m_channel;
}

BleSpectrumSignalParameters::~BleSpectrumSignalParameters()
{
    NS_LOG_FUNCTION(this);
    aip = nullptr;
    if (txAntenna)
        txAntenna = nullptr;
    if (txPhy)
        txPhy = nullptr;
    if (psd)
        psd = nullptr;
}

Ptr<SpectrumSignalParameters>
BleSpectrumSignalParameters::Copy() const
{
    NS_LOG_FUNCTION(this);
    return Create<BleSpectrumSignalParameters>(*this);
}

void
BleSpectrumSignalParameters::SetEvent(EventId event)
{
    m_event = event;
}

void
BleSpectrumSignalParameters::SetChannel(uint8_t channel)
{
    m_channel = channel;
}

void
BleSpectrumSignalParameters::SetBer(double ber)
{
    m_ber = ber;
}

EventId
BleSpectrumSignalParameters::GetEvent()
{
    return m_event;
}

uint8_t
BleSpectrumSignalParameters::GetChannel()
{
    return m_channel;
}

double
BleSpectrumSignalParameters::GetBer()
{
    return m_ber;
}

} // namespace ns3
