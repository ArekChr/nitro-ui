import { NitroModulesProxy } from "./NitroModulesProxy"
import './installGlobals'

const hybridExample = NitroModulesProxy.createHybridObject('ExampleObject')
const message = hybridExample.getDeviceName()
export default message
