/**
 * Single seam for choosing how live device data reaches the UI. To swap in
 * the BLE transport when firmware is ready, replace the `createMockTransport`
 * call below with `createBleTransport()` (e.g. backed by react-native-ble-plx).
 *
 * Nothing else in the app should need to change — `useConnection` and the
 * Dev Console talk to the `DeviceTransport` interface, not a specific impl.
 */

import { createMockTransport } from './mock';
import type { DeviceTransport } from './types';

export const createDeviceTransport = (): DeviceTransport => createMockTransport();

export type { DeviceMessage, DeviceTransport, Status, TransportHandlers } from './types';
