#include "wigig-phy-common.h"

namespace ns3
{

uint16_t
GetChannelWidthForTransmission(WifiMode mode, uint16_t maxAllowedChannelWidth)
{
    WifiModulationClass modulationClass = mode.GetModulationClass();
    if (maxAllowedChannelWidth > 20 &&
        (modulationClass == WifiModulationClass::WIFI_MOD_CLASS_OFDM // all non-HT OFDM control and
                                                                     // management frames
         || modulationClass ==
                WifiModulationClass::WIFI_MOD_CLASS_ERP_OFDM)) // special case of beacons at 2.4 GHz
    {
        return 20;
    }
    // at 2.4 GHz basic rate can be non-ERP DSSS
    if (modulationClass == WifiModulationClass::WIFI_MOD_CLASS_DSSS ||
        modulationClass == WifiModulationClass::WIFI_MOD_CLASS_HR_DSSS)
    {
        return 22;
    }
    return maxAllowedChannelWidth;
}

uint16_t
GetChannelWidthForTransmission(WifiMode mode,
                               uint16_t operatingChannelWidth,
                               uint16_t maxSupportedChannelWidth)
{
    return GetChannelWidthForTransmission(mode,
                                          (operatingChannelWidth < maxSupportedChannelWidth)
                                              ? operatingChannelWidth
                                              : maxSupportedChannelWidth);
}
} // namespace ns3
