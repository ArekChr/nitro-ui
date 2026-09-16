#import "HermesExample.h"
#include <hermes/hermes.h>

NSString *HermesExampleEvaluate(void) {
  try {
    auto runtime = facebook::hermes::makeHermesRuntime();
    auto result = runtime->evaluateJavaScript(
        std::make_shared<facebook::jsi::StringBuffer>(
            "'Hermes V1: ' + (6 * 7) + ' · ' + new Intl.NumberFormat('en-US').format(1234)"),
        "example.js");
    auto text = result.asString(*runtime).utf8(*runtime);
    return [[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSUTF8StringEncoding];
  } catch (const std::exception& error) {
    return [NSString stringWithFormat:@"Hermes failed: %s", error.what()];
  }
}
