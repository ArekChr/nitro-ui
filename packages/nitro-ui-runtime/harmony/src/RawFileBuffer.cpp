#include "RawFileBuffer.hpp"
#include <cstdint>
#include <rawfile/raw_file.h>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>

namespace margelo::nitro::runtime {

namespace {
struct CloseRawFile {
  void operator()(RawFile64* file) const {
    OH_ResourceManager_CloseRawFile64(file);
  }
};
} // namespace

RawFileBuffer::RawFileBuffer(const NativeResourceManager* manager, const std::string& name) {
  std::unique_ptr<RawFile64, CloseRawFile> file(OH_ResourceManager_OpenRawFile64(manager, name.c_str()));
  if (file == nullptr)
    throw std::runtime_error("Could not open rawfile " + name + ".");
  RawFileDescriptor64 descriptor{};
  if (OH_ResourceManager_GetRawFileDescriptor64(file.get(), &descriptor)) {
    const auto page = static_cast<int64_t>(sysconf(_SC_PAGESIZE));
    const int64_t offset = descriptor.start % page;
    const auto mappingSize = static_cast<size_t>(descriptor.length + offset);
    void* mapping = mmap(nullptr, mappingSize, PROT_READ, MAP_PRIVATE, descriptor.fd, descriptor.start - offset);
    OH_ResourceManager_ReleaseRawFileDescriptor64(&descriptor);
    // Hermes bytecode must be 4-byte aligned; the packer does not promise that, so misaligned files are copied.
    if (mapping != MAP_FAILED && offset % 8 == 0) {
      _mapping = mapping;
      _mappingSize = mappingSize;
      _data = static_cast<const uint8_t*>(mapping) + offset;
      _size = static_cast<size_t>(descriptor.length);
      return;
    }
    if (mapping != MAP_FAILED)
      munmap(mapping, mappingSize);
  }
  const int64_t length = OH_ResourceManager_GetRawFileSize64(file.get());
  if (length < 0)
    throw std::runtime_error("Could not read rawfile " + name + ".");
  _copy = std::unique_ptr<uint8_t[]>(new uint8_t[length > 0 ? length : 1]);
  if (length > 0 && OH_ResourceManager_ReadRawFile64(file.get(), _copy.get(), length) != length)
    throw std::runtime_error("Could not read rawfile " + name + ".");
  _data = _copy.get();
  _size = static_cast<size_t>(length);
}

RawFileBuffer::~RawFileBuffer() {
  if (_mapping != nullptr)
    munmap(_mapping, _mappingSize);
}

size_t RawFileBuffer::size() const {
  return _size;
}

const uint8_t* RawFileBuffer::data() const {
  return _data;
}

} // namespace margelo::nitro::runtime
