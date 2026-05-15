/**
 * Single seam for choosing how live device data reaches the UI.
 *
 *   - Web target → Web Bluetooth (browser device picker).
 *   - Native target → mock simulator until react-native-ble-plx is wired up.
 *
 * Nothing else in the app should need to change — `useConnection` and the
 * Dev Console talk to the `DeviceTransport` interface, not a specific impl.
 */

import { Platform } from 'react-native';

import { createMockTransport } from './mock';
import { createWebBleTransport } from './web-ble';
import type { DeviceTransport } from './types';

export const createDeviceTransport = (): DeviceTransport => {
  if (Platform.OS === 'web') return createWebBleTransport();
  return createMockTransport();
};

export type {
  DeviceInfo,
  DeviceMessage,
  DeviceTransport,
  Status,
  TransportHandlers,
  WeightSlot,
} from './types';
