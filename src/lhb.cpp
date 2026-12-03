#include "lhb.h"

#include <app-common/zap-generated/ids/Attributes.h>
#include <app-common/zap-generated/ids/Clusters.h>
#include <app/ConcreteAttributePath.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/hci.h>

static bt_uuid_128 uuid = BT_UUID_INIT_128(
    BT_UUID_128_ENCODE(0x00001525, 0x1212, 0xefde, 0x1523, 0x785feabcd124ULL));

static constexpr bt_addr_le_t addr[] = {};

static bt_conn *connection;
static size_t index = ARRAY_SIZE(addr);
static uint8_t power;

static void connect() {
  while (index < ARRAY_SIZE(addr)) {
    if (!bt_conn_le_create(&addr[index++], BT_CONN_LE_CREATE_CONN,
                           BT_LE_CONN_PARAM_DEFAULT, &connection))
      return;
  }
}

static void release() {
  auto *conn = connection;
  connection = nullptr;
  bt_conn_unref(conn);
}

static void connected(bt_conn *conn, uint8_t err) {
  if (conn != connection)
    return;

  if (err) {
    release();
    return;
  }

  static bt_gatt_discover_params discovery{
      .uuid = &uuid.uuid,
      .func = [](bt_conn *conn, const bt_gatt_attr *attr,
                 bt_gatt_discover_params *) -> uint8_t {
        if (attr) {
          static bt_gatt_write_params write{
              .func =
                  [](bt_conn *conn, uint8_t, bt_gatt_write_params *) {
                    bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
                  },
              .handle = bt_gatt_attr_value_handle(attr),
              .data = &power,
              .length = 1,
          };

          if (!bt_gatt_write(conn, &write))
            return BT_GATT_ITER_STOP;
        }

        bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
        return BT_GATT_ITER_STOP;
      },
      .start_handle = 1,
      .end_handle = 0xffff,
      .type = BT_GATT_DISCOVER_CHARACTERISTIC,
  };

  if (bt_gatt_discover(conn, &discovery))
    bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
}

static void disconnected(bt_conn *conn, uint8_t) {
  if (conn == connection)
    release();
}

void lhb_init() {
  static bt_conn_cb callbacks{.connected = connected,
                              .disconnected = disconnected,
                              .recycled = connect};
  bt_conn_cb_register(&callbacks);
}

void MatterPostAttributeChangeCallback(
    const chip::app::ConcreteAttributePath &path, uint8_t type, uint16_t size,
    uint8_t *value) {
  if (connection)
    return;

  if (path.mEndpointId == 0 ||
      path.mClusterId != chip::app::Clusters::OnOff::Id ||
      path.mAttributeId != chip::app::Clusters::OnOff::Attributes::OnOff::Id)
    return;

  if (size != 1 || !value)
    return;

  power = *value ? 1 : 0;
  index = 0;

  connect();
}
