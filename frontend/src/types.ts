export enum SYSTEM_STATUS {
  NONE = "draw",
  WSBINARY = "wsbinary",
  // SYSTEM
  UPDATE = "update",
  LOADING = "loading",
}

export interface ScheduleItem {
  pluginId: number;
  duration: number;
}

export type BrightnessSchedule = {
  enabled: boolean;
  startTime: string;
  endTime: string;
  brightness: number;
  active: boolean;
};

export interface StoreActions {
  setIsActiveScheduler: (isActive: boolean) => void;
  setRotation: (rotation: number) => void;
  setPlugins: (plugins: []) => void;
  setPlugin: (plugin: number) => void;
  setBaseBrightness: (brightness: number) => void;
  setBrightness: (brightness: number) => void;
  setBrightnessSchedule: (schedule: BrightnessSchedule) => void;
  setIndexMatrix: (indexMatrix: number[]) => void;
  setLeds: (leds: number[]) => void;
  setSystemStatus: (systemStatus: SYSTEM_STATUS) => void;
  setSchedule: (items: ScheduleItem[]) => void;
  setArtnetUniverse: (artnetUniverse: number) => void;
  setGOLDelay: (GOLDelay: number) => void;
  setLivePreview: (enabled: boolean) => void;
  setPower: (power: boolean) => void;
  setRandomActive: (randomActive: boolean) => void;
  setRandomInterval: (randomInterval: number) => void;
  send: (message: string | ArrayBuffer) => void;
}

export interface Store {
  isActiveScheduler: boolean;
  rotation: number;
  baseBrightness: number;
  brightness: number;
  brightnessSchedule: BrightnessSchedule;
  indexMatrix: number[];
  leds: number[];
  plugins: { id: number; name: string }[];
  plugin: number;
  artnetUniverse: number;
  GOLDelay: number;
  systemStatus: SYSTEM_STATUS;
  connectionState: () => number;
  connectionStatus?: string;
  schedule: ScheduleItem[];
  livePreview: boolean;
  power: boolean;
  randomActive: boolean;
  randomInterval: number;
}

export interface IToastContext {
  toast: (text: string, duration: number) => void;
}
