/** @type {import('tailwindcss').Config} */
module.exports = {
  content: [
    './app/**/*.{ts,tsx}',
    './components/**/*.{ts,tsx}',
  ],
  presets: [require('nativewind/preset')],
  darkMode: 'class',
  theme: {
    extend: {
      // Onest design-system palette. `-dark` suffixes are the dark-mode
      // counterparts, paired with `dark:` class prefixes at the call site
      // (e.g. bg-surface dark:bg-surface-dark).
      // Keep in sync with Colors.light / Colors.dark in constants/theme.ts.
      colors: {
        primary: '#3C50E0',
        'primary-dark': '#3C50E0',
        'on-primary': '#FFFFFF',
        'on-primary-dark': '#FFFFFF',

        secondary: '#3B4C6B',
        'secondary-dark': '#8B9DC1',

        background: '#F5F8FA',
        'background-dark': '#171E2B',

        surface: '#FFFFFF',
        'surface-dark': '#20293C',
        'surface-container': '#EBF0F3',
        'surface-container-dark': '#303F5D',

        'on-surface': '#1C2434',
        'on-surface-dark': '#FFFFFF',
        'on-surface-muted': '#546E7A',
        'on-surface-muted-dark': '#8E91A9',

        outline: '#C1C3D7',
        'outline-dark': '#667EAD',

        // Brushing duration buckets (used by DayCircle). Mid buckets are yellow
        // so the ramp reads bad→ok→good→great as red→amber→yellow→green.
        'brush-none': '#37486B',
        'brush-short': '#D33648',
        'brush-ok': '#F2B01E',
        'brush-good': '#FFD23F',
        'brush-great': '#08C291',
      },
      borderRadius: {
        'md3-sm': '8px',
        'md3-md': '12px',
        'md3-lg': '16px',
        'md3-xl': '28px',
      },
    },
  },
  plugins: [],
};
