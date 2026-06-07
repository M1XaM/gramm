import { Modal, Pressable, ScrollView, View } from 'react-native';
import { SafeAreaView } from 'react-native-safe-area-context';

import { ThemedText } from '@/components/themed-text';
import { Button } from '@/components/ui/button';
import { Colors } from '@/constants/theme';
import { useColorScheme } from '@/hooks/use-color-scheme';
import type { DeviceMessage, Status } from '@/hooks/use-connection';

type DevConsoleProps = {
  visible: boolean;
  onClose: () => void;
  status: Status;
  messages: DeviceMessage[];
  onClear: () => void;
};

const formatTime = (ts: number): string => {
  const d = new Date(ts);
  const hh = d.getHours().toString().padStart(2, '0');
  const mm = d.getMinutes().toString().padStart(2, '0');
  const ss = d.getSeconds().toString().padStart(2, '0');
  const ms = d.getMilliseconds().toString().padStart(3, '0');
  return `${hh}:${mm}:${ss}.${ms}`;
};

export const DevConsole = ({ visible, onClose, status, messages, onClear }: DevConsoleProps) => {
  const colorScheme = useColorScheme();
  const mutedColor = Colors[colorScheme].muted;
  const isLive = status === 'connected';

  return (
    <Modal
      visible={visible}
      animationType="slide"
      presentationStyle="pageSheet"
      onRequestClose={onClose}
    >
      <SafeAreaView
        className="flex-1 bg-background dark:bg-background-dark"
        edges={['top', 'bottom']}
      >
        {/* Header */}
        <View className="flex-row items-center justify-between px-5 pt-4 pb-2">
          <View className="flex-row items-center gap-2">
            <ThemedText type="title">Dev Console</ThemedText>
            {isLive && (
              <View className="flex-row items-center gap-1 ml-2 px-2 py-0.5 rounded-full bg-brush-short/30">
                <View className="w-1.5 h-1.5 rounded-full bg-brush-short" />
                <ThemedText className="text-xs font-semibold">LIVE</ThemedText>
              </View>
            )}
          </View>
          <Pressable
            accessibilityRole="button"
            onPress={onClose}
            className="px-3 py-1 rounded-full active:opacity-60"
          >
            <ThemedText type="defaultSemiBold" className="text-primary dark:text-primary-dark">
              Close
            </ThemedText>
          </Pressable>
        </View>

        <View className="flex-row items-center justify-between px-5 pb-3">
          <ThemedText style={{ color: mutedColor }}>
            {messages.length} message{messages.length === 1 ? '' : 's'}
          </ThemedText>
          <Button
            label="Clear"
            variant="text"
            onPress={onClear}
            disabled={messages.length === 0}
          />
        </View>

        {/* Message list */}
        <ScrollView
          className="flex-1 bg-surface-container dark:bg-surface-container-dark"
          contentContainerClassName="px-5 py-3"
        >
          {messages.length === 0 ? (
            <View className="items-center pt-10">
              <ThemedText style={{ color: mutedColor }}>
                {isLive ? 'Waiting for the first message…' : 'Connect the device to stream data.'}
              </ThemedText>
            </View>
          ) : (
            messages.map((m, i) => (
              <View
                key={m.id ?? `${m.ts}-${m.type}-${i}`}
                className="mb-2 bg-surface dark:bg-surface-dark rounded-md3-md p-3"
              >
                <View className="flex-row justify-between">
                  <ThemedText type="defaultSemiBold" className="text-primary dark:text-primary-dark">
                    {m.type}
                  </ThemedText>
                  <ThemedText
                    style={{ color: mutedColor, fontFamily: 'monospace' }}
                    className="text-xs"
                  >
                    {formatTime(m.ts)}
                  </ThemedText>
                </View>
                <ThemedText
                  style={{ fontFamily: 'monospace' }}
                  className="text-xs mt-1"
                >
                  {JSON.stringify({ type: m.type, value: m.value, ts: m.ts })}
                </ThemedText>
              </View>
            ))
          )}
        </ScrollView>
      </SafeAreaView>
    </Modal>
  );
};
