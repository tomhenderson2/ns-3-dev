/*
 * Copyright (c) 2018, 2024 University of Washington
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
 * Author: Sébastien Deronne <sebastien.deronne@gmail.com>
 */

#ifndef NEW_OBSS_PD_ALGORITHM_H
#define NEW_OBSS_PD_ALGORITHM_H

#include "obss-pd-algorithm.h"

namespace ns3
{

class NewWifiController;
class WifiNetDevice;
class HeSigAParameters;

/**
 * \brief New OBSS PD algorithm
 * \ingroup wifi
 *
 * This is mainly a forwarding class to the NewWifiController
 */
class NewObssPdAlgorithm : public ObssPdAlgorithm
{
  public:
    NewObssPdAlgorithm();

    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();

    void SetController(Ptr<NewWifiController> controller);

    void ConnectWifiNetDevice(const Ptr<WifiNetDevice> device) override;
    void ReceiveHeSigA(HeSigAParameters params) override;

  protected:
    void DoDispose() override;
    void DoInitialize() override;

  private:
    Ptr<NewWifiController> m_controller; //!< Pointer to NewWifiManager
};

} // namespace ns3

#endif /* NEW_OBSS_PD_ALGORITHM_H */
