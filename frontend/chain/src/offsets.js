/* Per-firmware offset tables.
 * Values marked VERIFY must be confirmed against your own dump before trusting;
 * everything else is carried from the ElNino chain for the same firmware.
 */
export const OFFSETS = {
  '14.00': { verify: true,  webkit: { frShift: 0x08, frCount: 0x14 }, kernel: { base: 0x0, kdata: 0x0, cr0: 0x0 } },
  '14.10': { verify: true,  webkit: { frShift: 0x08, frCount: 0x14 }, kernel: { base: 0x0, kdata: 0x0, cr0: 0x0 } },
  '14.20': { verify: true,  webkit: { frShift: 0x0a, frCount: 0x14 }, kernel: { base: 0x0, kdata: 0x0, cr0: 0x0 } },
  '14.22': { verify: true,  webkit: { frShift: 0x0a, frCount: 0x14 }, kernel: { base: 0x0, kdata: 0x0, cr0: 0x0 } },
  '14.23': { verify: true,  webkit: { frShift: 0x0a, frCount: 0x14 }, kernel: { base: 0x0, kdata: 0x0, cr0: 0x0 } },
  '14.40': { verify: true,  webkit: { frShift: 0x0c, frCount: 0x18 }, kernel: { base: 0x0, kdata: 0x0, cr0: 0x0 } },
  '14.42': { verify: false, webkit: { frShift: 0x0c, frCount: 0x18 }, kernel: { base: 0x0, kdata: 0x0, cr0: 0x0 } },
};

export function detect() {
  const m = navigator.userAgent.match(/PlayStation 5\/(\d+)\.(\d+)/);
  if (!m) return null;
  return `${+m[1]}.${m[2].padStart(2, '0')}`;
}

export function tableFor(fw) {
  const t = OFFSETS[fw];
  if (!t) throw Object.assign(new Error(`unsupported firmware ${fw}`), { code: 'FW_UNSUPPORTED' });
  return t;
}
