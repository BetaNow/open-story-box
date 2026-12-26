// The box settings added after the volume: values, limits, and which ones this box knows (pure
// functions).
import { tooManyBytes } from './labels.js';

export const MODELS = [
  { value: 'classic', label: 'Classic' },
  { value: 'rugby', label: 'Rugby' },
  { value: 'football', label: 'Football (soccer)' },
  { value: 'space', label: 'Space' },
];

// The box keeps 40 bytes of name (UTF-8): an accent takes 2, an emoji 4.
export const NAME_MAX_BYTES = 40;
export const NAME_TOO_LONG = 'Name too long.';

export function nameTooLong(text) {
  return tooManyBytes(text, NAME_MAX_BYTES);
}

const KNOWN = {
  model: (v) => MODELS.some((m) => m.value === v),
  name: (v) => typeof v === 'string',
  volumeReversed: (v) => typeof v === 'boolean',
};

// Keys of GET /api/settings this page can offer. An older box does not send them: stay hidden.
export function supportedSettings(settings) {
  return Object.keys(KNOWN).filter((key) => KNOWN[key](settings?.[key]));
}

export function settingSavedMessage(key, value) {
  if (key === 'model') return `Box model: ${MODELS.find((m) => m.value === value)?.label || value}.`;
  if (key === 'name') return value ? 'Name saved.' : 'Name removed.';
  return value ? 'Volume knob reversed.' : 'Volume knob back to normal.';
}
