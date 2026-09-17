import { HybridObject } from "nitro-modules";
import type { ReactNitroReconcilerHostConfig } from "../types/shared";

export interface UIManager extends HybridObject<{}> {
  createInstance: ReactNitroReconcilerHostConfig["createInstance"];
}
