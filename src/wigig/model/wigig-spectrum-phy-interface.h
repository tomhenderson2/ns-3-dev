/*
 * Copyright (c) 2009 CTTC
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
 * Author: Nicola Baldo <nbaldo@cttc.es>
 */

#ifndef WIGIG_SPECTRUM_PHY_INTERFACE_H
#define WIGIG_SPECTRUM_PHY_INTERFACE_H

#include "ns3/spectrum-phy.h"

namespace ns3
{

class SpectrumWigigPhy;

/**
 * \ingroup wigig
 *
 * This class is an adaptor between class SpectrumWigigPhy (which inherits
 * from WigigPhy) and class SpectrumChannel (which expects objects derived
 * from class SpectrumPhy to be connected to it).
 *
 * The adaptor is used only in the receive direction; in the transmit
 * direction, the class SpectrumWigigPhy constructs signal parameters
 * and directly accesses the SpectrumChannel
 */
class WigigSpectrumPhyInterface : public SpectrumPhy
{
  public:
    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();
    WigigSpectrumPhyInterface();
    /**
     * Connect SpectrumWigigPhy object
     * \param phy SpectrumWigigPhy object to be connected to this object
     */
    void SetSpectrumWigigPhy(const Ptr<SpectrumWigigPhy> phy);

    Ptr<NetDevice> GetDevice() const override;
    void SetDevice(const Ptr<NetDevice> d) override;
    void SetMobility(const Ptr<MobilityModel> m) override;
    Ptr<MobilityModel> GetMobility() const override;
    void SetChannel(const Ptr<SpectrumChannel> c) override;
    Ptr<const SpectrumModel> GetRxSpectrumModel() const override;
    Ptr<Object> GetAntenna() const override;
    void StartRx(Ptr<SpectrumSignalParameters> params) override;

  private:
    void DoDispose() override;
    Ptr<SpectrumWigigPhy> m_spectrumWigigPhy; ///< spectrum phy
    Ptr<NetDevice> m_netDevice;               ///< the device
    Ptr<SpectrumChannel> m_channel;           ///< spectrum channel
};

} // namespace ns3

#endif /* WIGIG_SPECTRUM_PHY_INTERFACE_H */
