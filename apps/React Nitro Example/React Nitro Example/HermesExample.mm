#import "HermesExample.h"
#include <hermes/hermes.h>

NSString *HermesExampleEvaluate(void) {
  NSString *path = [NSBundle.mainBundle.bundlePath stringByAppendingPathComponent:@"main.js"];
  NSString *source = [NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
  try {
    auto runtime = facebook::hermes::makeHermesRuntime();
    auto buffer = std::make_shared<facebook::jsi::StringBuffer>(source.UTF8String);
    runtime->evaluateJavaScript(buffer, "main.js");
    auto text = runtime->global().getProperty(*runtime, "NitroExample").asString(*runtime).utf8(*runtime);
    return [[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSUTF8StringEncoding];
  } catch (const std::exception& error) {
    return [NSString stringWithFormat:@"Hermes failed: %s", error.what()];
  }
}
