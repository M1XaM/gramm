import { Pressable, Text, type PressableProps } from 'react-native';

type Variant = 'filled' | 'tonal' | 'text';

type ButtonProps = Omit<PressableProps, 'children'> & {
  label: string;
  variant?: Variant;
  /** Takes over the whole row. */
  block?: boolean;
};

const containerByVariant: Record<Variant, string> = {
  filled: 'bg-primary dark:bg-primary-dark active:opacity-90',
  tonal:
    'bg-surface-container dark:bg-surface-container-dark active:opacity-90 border border-outline/40 dark:border-outline-dark/40',
  text: 'bg-transparent active:opacity-60',
};

const labelByVariant: Record<Variant, string> = {
  filled: 'text-on-primary dark:text-on-primary-dark',
  tonal: 'text-on-surface dark:text-on-surface-dark',
  text: 'text-primary dark:text-primary-dark',
};

export function Button({
  label,
  variant = 'filled',
  block = false,
  className = '',
  ...rest
}: ButtonProps) {
  return (
    <Pressable
      accessibilityRole="button"
      className={`rounded-md3-xl px-5 py-3 items-center justify-center ${containerByVariant[variant]} ${
        block ? 'w-full' : 'self-start'
      } ${className}`}
      {...rest}
    >
      <Text className={`text-base font-semibold ${labelByVariant[variant]}`}>{label}</Text>
    </Pressable>
  );
}
