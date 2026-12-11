#pragma once

#include <jsi/jsi.h>
#include <memory>
#include <rawfile/raw_file_manager.h>
#include <string>

namespace margelo::nitro::runtime {

using namespace margelo;
using namespace facebook;

// HAP rawfiles are stored uncompressed, so they are mapped from the package; anything else is read into memory.
class RawFileBuffer final : public jsi::Buffer {
public:
  RawFileBuffer(const NativeResourceManager* manager, const std::string& name);
  RawFileBuffer(const RawFileBuffer&) = delete;
  RawFileBuffer& operator=(const RawFileBuffer&) = delete;
  ~RawFileBuffer() override;

  size_t size() const override;
  const uint8_t* data() const override;

private:
  void* _mapping = nullptr;
  size_t _mappingSize = 0;
  std::unique_ptr<uint8_t[]> _copy;
  const uint8_t* _data = nullptr;
  size_t _size = 0;
};

} // namespace margelo::nitro::runtime
