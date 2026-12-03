#include <cstring>
#include "memory_stream.h"

namespace ygo {

MemoryStream::MemoryStream(const void* memory, size_t len, const irr::io::path& fileName)
	: buffer_(static_cast<const uint8_t*>(memory)),
	len_(len > static_cast<size_t>(LONG_MAX) ? static_cast<size_t>(LONG_MAX) : len),
	pos_(0),
	filename_(fileName) {}

//! returns how much was read
size_t MemoryStream::read(void* dest, size_t sizeToRead) {
	if (!dest || !buffer_ || pos_ >= len_)
		return 0;

	const size_t available = len_ - pos_;
	const size_t amount = (sizeToRead > available) ? available : sizeToRead;
	std::memcpy(dest, buffer_ + pos_, amount);
	pos_ += amount;
	return amount;
}

//! changes position in file, returns true if successful
//! if relativeMovement==true, the pos is changed relative to current pos,
//! otherwise from begin of file
bool MemoryStream::seek(long finalPos, bool relativeMovement) {
	if (relativeMovement) {
		if (finalPos > 0 && static_cast<size_t>(finalPos) > len_ - pos_)
			return false;
		const int64_t target = static_cast<int64_t>(pos_) + finalPos;
		if (target < 0 || static_cast<size_t>(target) > len_)
			return false;

		pos_ = static_cast<size_t>(target);
	}
	else {
		if (finalPos < 0 || static_cast<size_t>(finalPos) > len_)
			return false;

		pos_ = static_cast<size_t>(finalPos);
	}
	return true;
}

//! returns size of file
long MemoryStream::getSize() const {
	return len_;
}

//! returns where in the file we are.
long MemoryStream::getPos() const {
	return pos_;
}

//! returns name of file
const irr::io::path& MemoryStream::getFileName() const {
	return filename_;
}

}
