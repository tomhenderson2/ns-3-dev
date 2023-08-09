set(source_files
    model/wigig-phy-state-helper.cc
    model/wigig-interference-helper.cc
    model/wigig-mac-header.cc
    model/mac-low.cc
    model/mac-low-transmission-parameters.cc
    model/wigig-mac-queue.cc
    model/wigig-mac-rx-middle.cc
    model/wigig-txop.cc
    model/wigig-mgt-headers.cc
    model/wigig-channel-access-manager.cc
    model/wigig-remote-station-manager.cc
    model/wigig-net-device.cc
    model/constant-rate-wigig-manager.cc
    model/wigig-qos-txop.cc
    model/wigig-msdu-aggregator.cc
    model/wigig-originator-block-ack-agreement.cc
    model/wigig-ctrl-headers.cc
    model/wigig-block-ack-agreement.cc
    model/wigig-block-ack-manager.cc
    model/block-ack-cache.cc
    model/wigig-tx-vector.cc
    model/wigig-mpdu-aggregator.cc
    model/wigig-frame-capture-model.cc
    model/simple-wigig-frame-capture-model.cc
    model/wigig-mac-queue-item.cc
    model/wigig-psdu.cc
    model/wigig-ppdu.cc
    model/dmg-capabilities.cc
    model/wigig-ack-policy-selector.cc
    model/constant-wigig-ack-policy-selector.cc
    model/codebook-analytical.cc
    model/codebook-numerical.cc
    model/codebook-parametric.cc
    model/codebook.cc
    model/adhoc-wigig-mac.cc
    model/ap-wigig-mac.cc
    model/dmg-ati-txop.cc
    model/dmg-beacon-txop.cc
    model/dmg-information-elements.cc
    model/sta-wigig-mac.cc
    model/wigig-mac.cc
    model/wigig-channel.cc
    model/wigig-phy.cc
    model/ext-headers.cc
    model/fields-headers.cc
    model/spectrum-wigig-phy.cc
    model/wigig-spectrum-phy-interface.cc
    model/dmg-error-model.cc
    model/qd-propagation-loss.cc
    model/qd-propagation-delay.cc
    model/qd-propagation-engine.cc
    model/qos-blocked-destinations.cc
    model/dmg-sls-txop.cc
    model/ideal-wigig-manager.cc
    model/rf-chain.cc
    model/wigig-phy-header.cc
    helper/codebook-parametric-helper.cc
    helper/wigig-mac-helper.cc
    helper/wigig-helper.cc
    helper/beamforming-trace-helper.cc
    model/wigig-phy-common.cc
    model/wigig-spectrum-value-helper.cc
)

set(header_files
    model/wigig-net-device.h
    model/wigig-interference-helper.h
    model/wigig-remote-station-manager.h
    model/constant-rate-wigig-manager.h
    model/wigig-mac-queue.h
    model/wigig-txop.h
    model/wigig-mac-header.h
    model/wigig-phy-state-helper.h
    model/wigig-qos-txop.h
    model/wigig-msdu-aggregator.h
    model/wigig-mgt-headers.h
    model/wigig-channel-access-manager.h
    model/wigig-mac-rx-middle.h
    model/mac-low.h
    model/mac-low-transmission-parameters.h
    model/wigig-originator-block-ack-agreement.h
    model/wigig-ctrl-headers.h
    model/wigig-block-ack-agreement.h
    model/wigig-block-ack-manager.h
    model/block-ack-cache.h
    model/wigig-tx-vector.h
    model/wigig-mpdu-aggregator.h
    model/ext-headers.h
    model/fields-headers.h
    model/dmg-capabilities.h
    model/wigig-mac.h
    model/ap-wigig-mac.h
    model/sta-wigig-mac.h
    model/adhoc-wigig-mac.h
    model/dmg-information-elements.h
    model/dmg-beacon-txop.h
    model/dmg-ati-txop.h
    model/codebook.h
    model/codebook-numerical.h
    model/codebook-analytical.h
    model/codebook-parametric.h
    model/wigig-channel.h
    model/wigig-phy.h
    model/spectrum-wigig-phy.h
    model/wigig-spectrum-phy-interface.h
    model/dmg-error-model.h
    model/qd-propagation-loss.h
    model/qd-propagation-delay.h
    model/qd-propagation-engine.h
    model/qos-blocked-destinations.h
    model/dmg-sls-txop.h
    model/ideal-wigig-manager.h
    model/rf-chain.h
    model/wigig-phy-header.h
    model/wigig-frame-capture-model.h
    model/simple-wigig-frame-capture-model.h
    model/wigig-mac-queue-item.h
    model/wigig-psdu.h
    model/wigig-ppdu.h
    model/wigig-ack-policy-selector.h
    model/constant-wigig-ack-policy-selector.h
    model/wigig-data-types.h
    helper/codebook-parametric-helper.h
    helper/wigig-helper.h
    helper/wigig-mac-helper.h
    helper/beamforming-trace-helper.h
    model/wigig-phy-common.h
    model/wigig-spectrum-value-helper.h
)

build_lib(
  LIBNAME wigig
  SOURCE_FILES ${source_files}
  HEADER_FILES ${header_files}
  LIBRARIES_TO_LINK
    ${libnetwork}
    ${libwifi}
    ${libspectrum}
  TEST_SOURCES
  #    examples/wigig-compare-access-schemes-example.cc
  #  examples/wigig-evaluate-achievable-throughput-example.cc
  #  examples/wigig-evaluate-beam-refinement-protocol-example.cc
  #  examples/wigig-evaluate-beamforming-cbap-example.cc
  #  examples/wigig-evaluate-beamforming-itxss-rtxss-example.cc
  #  examples/wigig-evaluate-codebook-analytical-example.cc
  #  examples/wigig-evaluate-multi-service-period-example.cc
  #  examples/wigig-evaluate-numerical-codebook-example.cc
  #  examples/wigig-evaluate-per-vs-snr-example.cc
  #  examples/wigig-evaluate-qd-channel-lroom-scenario-example.cc
  #  examples/wigig-evaluate-qd-channel-spatial-sharing.cc
  #  examples/wigig-evaluate-qd-dense-scenario-single-ap-example.cc
  #  examples/wigig-evaluate-talon-throughput-example.cc
  #  examples/wigig-evaluate-trafficstream-allocation-example.cc
  #  examples/wigig-test-beamformedlink-maintenance-example.cc
)

