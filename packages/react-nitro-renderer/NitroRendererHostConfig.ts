import type ReactReconciler from "react-reconciler";
import createReconciler from "react-reconciler";
import type { HybridObject } from "nitro-modules";

interface HostComponentInstance extends HybridObject<{}> {
}

interface TextComponentInstance extends HostComponentInstance {
}

interface RootElement extends HostComponentInstance {
//   type: "RootElement";
}

const HostConfig: ReactReconciler.HostConfig<
  // type - react transforms <MyHostComp> to a "MyHostComp" string
  string,
  // props - the props that can be passed to a fiber node, at this point unknown/unspecific
  Record<string, unknown>,
  // container - the renderer's root destination
  RootElement,
  // Instance - instances of host elements
  HostComponentInstance,
  // TextInstance - React distinguishes text from other elements
  TextComponentInstance,
  // Suspense instance
  HostComponentInstance | TextComponentInstance,
  // TODO: Hydratable instance
  never, // TODO: can we leverage hydration somehow (fast first app render from previous state?)
  // FormInstance
  never,
  // PublicInstance,
  HostComponentInstance | TextComponentInstance,
  // TODO: HostContext - Context provided to the host components. not decided yet.
  Readonly<{}>,
  // ChildSet - only used in persistence/none-mutation node (e.g. fabric)
  never,
  // TODO: TimeoutHandle - used for scheduling timeouts
  ReturnType<typeof setTimeout>,
  // NoTimeout  tbh no clue what this is
  -1,
  // TransitionStatus - Seems to be only used by ReactDOM for form actions
  null
> = {
  // As react is running on the UI thread, we can use mutation mode directly!
  supportsMutation: true,
  // If mutation is true, this has to be false
  supportsPersistence: false,
};

const Renderer = createReconciler(HostConfig);

export default Renderer;