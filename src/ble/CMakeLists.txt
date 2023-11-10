set(source_files
    model/ble-error-model.cc
    model/ble-phy.cc
    model/ble-spectrum-signal-parameters.cc
    model/ble-net-device.cc
    model/ble-bb-manager.cc
    model/ble-air-interface-packet.cc
    model/ble-phy-channel-pdu.cc
    model/ble-link.cc
    model/ble-link-controller.cc
    model/ble-link-manager.cc
    model/ble-link-layer-header.cc
    model/ble-link-layer-trailer.cc
    model/ble-application.cc
    model/ble-queue-disc-item.cc
    model/adv-header.cc
    model/ll-control-header.cc
    model/l2cap-header.cc
    model/ble-gap.cc
    model/ble-l2cap.cc
    helper/ble-helper.cc
)

set(header_files
    model/constants.h
    model/ble-error-model.h
    model/ble-phy.h
    model/ble-spectrum-signal-parameters.h
    model/ble-net-device.h
    model/ble-bb-manager.h
    model/ble-air-interface-packet.h
    model/ble-phy-channel-pdu.h
    model/ble-link.h
    model/ble-link-controller.h
    model/ble-link-manager.h
    model/ble-link-layer-header.h
    model/ble-link-layer-trailer.h
    model/ble-application.h
    model/ble-queue-disc-item.h
    model/adv-header.h
    model/ll-control-header.h
    model/l2cap-header.h
    model/ble-gap.h
    model/ble-l2cap.h
    helper/ble-helper.h
)

build_lib(
  LIBNAME ble
  SOURCE_FILES ${source_files}
  HEADER_FILES ${header_files}
  LIBRARIES_TO_LINK
    ${libcore}
    ${libnetwork}
    ${libmobility}
    ${libspectrum}
    ${libpropagation}
    ${libenergy}
  TEST_SOURCES
  test/ble-test-suite.cc
  test/ble-test-suite-broadcast.cc
)

