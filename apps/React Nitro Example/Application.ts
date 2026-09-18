import { NitroModules } from "nitro-modules"
import type { Application as TApplication } from "../../packages/react-nitro-renderer/src/specs/Application.nitro"

export const Application = NitroModules.createHybridObject<TApplication>('Application')
