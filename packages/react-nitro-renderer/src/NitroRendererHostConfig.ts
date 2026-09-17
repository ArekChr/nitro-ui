import createReconciler from "react-reconciler";
import { NitroModules, type HybridObject } from "nitro-modules";
import { UIManager } from "./specs/UIManager.nitro";

export const uiManager = NitroModules.createHybridObject<UIManager>('UIManager');

import type { ReactNitroReconcilerHostConfig } from "./types/shared";

const HostConfig: ReactNitroReconcilerHostConfig = {
  // As react is running on the UI thread, we can use mutation mode directly!
  supportsMutation: true,
  // If mutation is true, this has to be false
  supportsPersistence: false,

  createInstance: uiManager.createInstance,
};

const Renderer = createReconciler(HostConfig);

export default Renderer;