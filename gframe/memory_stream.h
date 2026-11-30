#ifndef MEMORY_STREAM_H
#define MEMORY_STREAM_H

#include <IReadFile.h>

namespace ygo {

	class MemoryStream : public irr::io::IReadFile {
	public:
		//! Constructor
		MemoryStream(const void* memory, size_t len, const irr::io::path& fileName);
		MemoryStream(const MemoryStream&) = delete;

		//! Destructor
		~MemoryStream() override = default;

		//! returns how much was read
		size_t read(void* buffer, size_t sizeToRead) override;

		//! changes position in file, returns true if successful
		bool seek(long finalPos, bool relativeMovement = false) override;

		//! returns size of file
		long getSize() const override;

		//! returns where in the file we are.
		long getPos() const override;

		//! returns name of file
		const irr::io::path& getFileName() const override;

	private:
		const uint8_t* const buffer_{};
		const size_t len_{};
		size_t pos_{};
		const irr::io::path filename_;
	};

} // namespace ygo

#endif // MEMORY_STREAM_H
