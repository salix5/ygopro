#include "replay.h"
#include <algorithm>
#define LZMA_API_STATIC
#include <lzma.h>
#include "config.h"
#include "deck.h"
#include "file_system.h"
#include "deck_manager.h"
#include "single_mode.h"

namespace ygo {

Replay::~Replay() {
	if (fp) {
		std::fclose(fp);
		fp = nullptr;
	}
}
void Replay::BeginRecord() {
	if(!FileUtils::IsDirExists(L"./replay") && !FileUtils::MakeDir(L"./replay"))
		return;
	Reset();
	is_recording = true;
	fp = std::fopen("./replay/_LastReplay.yrp", "wb");
}
void Replay::WriteHeader(const ExtendedReplayHeader& header) {
	if (!is_recording)
		return;
	pheader = header;
	if (!fp)
		return;
	std::rewind(fp);
	std::fwrite(&header, sizeof header, 1, fp);
	std::fflush(fp);
	std::fseek(fp, sizeof(header) + replay_data.size(), SEEK_SET);
}
void Replay::WriteData(const void* data, size_t length, bool flush) {
	if(!is_recording)
		return;
	if (length > MAX_REPLAY_SIZE - replay_data.size())
		return;
	if (length == 0)
		return;
	BufferIO::VectorWriteBlock(replay_data, data, length);
	if (!fp)
		return;
	std::fwrite(data, length, 1, fp);
	if(flush)
		std::fflush(fp);
}
void Replay::WriteInt32(int32_t data, bool flush) {
	Write<int32_t>(data, flush);
}
size_t Replay::WriteResponse(const void* data, size_t length) {
	if(!is_recording || !data)
		return 0;
	const size_t response_length = std::min<size_t>(length, UINT8_MAX);
	if(!response_length)
		return 0;
	const size_t total_length = sizeof(uint8_t) + response_length;
	if (total_length > MAX_REPLAY_SIZE - replay_data.size())
		return 0;
	Write<uint8_t>(static_cast<uint8_t>(response_length), false);
	WriteData(data, response_length);
	return total_length;
}
bool Replay::RemoveData(size_t length) {
	if(!is_recording)
		return false;
	if(length > replay_data.size())
		return false;
	//replay_size -= length;
	replay_data.resize(replay_data.size() - length);
	if (!fp)
		return true;
	std::fflush(fp);
	std::fseek(fp, sizeof(pheader) + replay_data.size(), SEEK_SET);
	return true;
}
void Replay::Flush() {
	if (!is_recording || !fp)
		return;
	std::fflush(fp);
}
void Replay::EndRecord() {
	if(!is_recording)
		return;
	if (fp){
		std::fclose(fp);
		fp = nullptr;
	}
	pheader.base.datasize = replay_data.size();
	pheader.base.flag |= REPLAY_COMPRESSED;
	lzma_options_lzma opt;
	lzma_lzma_preset(&opt, 5);
	opt.dict_size = HEADER_DICT_SIZE;
	opt.lc = 3;
	opt.lp = 0;
	opt.pb = 2;
	opt.nice_len = 32;
	opt.mf = LZMA_MF_BT4;
	opt.ext_flags = 0;
	lzma_filter filters[2];
	filters[0].id = LZMA_FILTER_LZMA1EXT;
	filters[0].options = &opt;
	filters[1].id = LZMA_VLI_UNKNOWN;
	filters[1].options = nullptr;
	lzma_properties_encode(&filters[0], pheader.base.props);
	size_t out_pos = 0;
	comp_data.resize(MAX_COMP_SIZE);
	lzma_ret lret = lzma_raw_buffer_encode(filters, nullptr, replay_data.data(), replay_data.size(), comp_data.data(), &out_pos, comp_data.size());
	if (lret != LZMA_OK) {
		std::memcpy(comp_data.data(), &lret, sizeof lret);
		comp_data.resize(sizeof lret);
	} else {
		comp_data.resize(out_pos);
	}
	is_recording = false;
}
bool Replay::SaveReplay(const wchar_t* base_name) {
	if(!FileUtils::IsDirExists(L"./replay") && !FileUtils::MakeDir(L"./replay"))
		return false;
	wchar_t filename[256]{};
	wchar_t path[256]{};
	BufferIO::CopyWideString(base_name, filename);
	FileUtils::SanitizeFilename(filename);
	if (myswprintf(path, L"./replay/%ls.yrp", filename) <= 0)
		return false;
	FILE* rfp = FileUtils::mywfopen(path, "wb");
	if(!rfp)
		return false;
	std::fwrite(&pheader, sizeof pheader, 1, rfp);
	std::fwrite(comp_data.data(), comp_data.size(), 1, rfp);
	std::fclose(rfp);
	return true;
}
bool Replay::OpenReplay(const wchar_t* name) {
	FILE* rfp = FileUtils::mywfopen(name, "rb");
	if(!rfp) {
		wchar_t fname[256];
		if (myswprintf(fname, L"./replay/%ls", name) <= 0)
			return false;
		rfp = FileUtils::mywfopen(fname, "rb");
	}
	if(!rfp)
		return false;

	bool correct_header = true;
	if (std::fread(&pheader, sizeof pheader.base, 1, rfp) < 1)
		correct_header = false;
	else if (pheader.base.id != REPLAY_ID_YRP1 && pheader.base.id != REPLAY_ID_YRP2)
		correct_header = false;
	else if (pheader.base.version < 0x12d0u)
		correct_header = false;
	else if (pheader.base.version >= 0x1353u && !(pheader.base.flag & REPLAY_UNIFORM))
		correct_header = false;
	if (!correct_header) {
		std::fclose(rfp);
		return false;
	}
	if (pheader.base.id == REPLAY_ID_YRP2) {
		std::rewind(rfp);
		if (std::fread(&pheader, sizeof pheader, 1, rfp) < 1) {
			std::fclose(rfp);
			return false;
		}
	}
	if (pheader.base.flag & REPLAY_COMPRESSED) {
		comp_data.resize(MAX_COMP_SIZE);
		size_t comp_size = std::fread(comp_data.data(), 1, comp_data.size(), rfp);
		comp_data.resize(comp_size);
		std::fclose(rfp);
		if (pheader.base.datasize > MAX_REPLAY_SIZE)
			return false;
		replay_data.resize(pheader.base.datasize);
		lzma_filter filter;
		filter.id = LZMA_FILTER_LZMA1;
		filter.options = nullptr;
		if (lzma_properties_decode(&filter, nullptr, pheader.base.props, SIZE_LZMA1_PROPS) != LZMA_OK)
			return false;
		lzma_options_lzma* lzma_opt = static_cast<lzma_options_lzma*>(filter.options);
		lzma_set_ext_size(*lzma_opt, replay_data.size());
		lzma_opt->ext_flags = LZMA_LZMA1EXT_ALLOW_EOPM;
		filter.id = LZMA_FILTER_LZMA1EXT;
		lzma_filter filters[2] = { filter, { LZMA_VLI_UNKNOWN, nullptr } };
		if (lzma_opt->dict_size > HEADER_DICT_SIZE) {
			lzma_filters_free(filters, nullptr);
			return false;
		}
		size_t in_pos = 0, out_pos = 0;
		lzma_ret lret = lzma_raw_buffer_decode(filters, nullptr, comp_data.data(), &in_pos, comp_data.size(), replay_data.data(), &out_pos, replay_data.size());
		lzma_filters_free(filters, nullptr);
		if (lret != LZMA_OK || out_pos != replay_data.size()) {
			replay_data.clear();
			return false;
		}
	} else {
		replay_data.resize(MAX_REPLAY_SIZE);
		size_t replay_size = std::fread(replay_data.data(), 1, replay_data.size(), rfp);
		std::fclose(rfp);
		replay_data.resize(replay_size);
	}
	is_replaying = true;
	can_read = true;
	if (!ReadInfo()) {
		is_replaying= false;
		can_read = false;
		return false;
	}
	info_offset = data_position;
	data_position = 0;
	return true;
}
bool Replay::DeleteReplay(const wchar_t* name) {
	std::wstring_view filename(name);
	if (filename.empty() || filename.find(L'/') != std::wstring_view::npos || filename.find(L'\\') != std::wstring_view::npos)
		return false;
	wchar_t fname[256];
	if(myswprintf(fname, L"./replay/%ls", name) <= 0)
		return false;
	return FileUtils::RemoveFile(fname);
}
bool Replay::RenameReplay(const wchar_t* oldname, const wchar_t* newname) {
	wchar_t old_path[256];
	wchar_t new_path[256];
	std::wstring_view oldFilename(oldname);
	std::wstring_view newFilename(newname);
	if (oldFilename.empty() || oldFilename.find(L'/') != std::wstring_view::npos || oldFilename.find(L'\\') != std::wstring_view::npos)
		return false;
	if (newFilename.empty() || newFilename.find(L'/') != std::wstring_view::npos || newFilename.find(L'\\') != std::wstring_view::npos)
		return false;
	if (myswprintf(old_path, L"./replay/%ls", oldname) <= 0)
		return false;
	if (myswprintf(new_path, L"./replay/%ls", newname) <= 0)
		return false;
	return FileUtils::Rename(old_path, new_path);
}
bool Replay::ReadNextResponse(unsigned char resp[]) {
	uint8_t len{};
	if (!ReadData(&len, sizeof len))
		return false;
	if (!ReadData(resp, len))
		return false;
	return true;
}
bool Replay::ReadName(std::wstring& name) {
	uint16_t buffer[20]{};
	if (!ReadData(buffer, sizeof buffer)) {
		return false;
	}
	wchar_t data[20]{};
	BufferIO::CopyCharArray(buffer, data);
	name = data;
	return true;
}
ExtendedReplayHeader Replay::ReadHeader() {
	return pheader;
}
bool Replay::ReadData(void* data, size_t length) {
	if (!is_replaying || !can_read)
		return false;
	if (length > replay_data.size() - data_position) {
		can_read = false;
		return false;
	}
	if (length)
		std::memcpy(data, replay_data.data() + data_position, length);
	data_position += length;
	return true;
}
int32_t Replay::ReadInt32() {
	return Read<int32_t>();
}
void Replay::Rewind() {
	data_position = 0;
	can_read = true;
}
void Replay::Reset() {
	if (fp) {
		std::fclose(fp);
		fp = nullptr;
	}
	is_recording = false;
	is_replaying = false;
	can_read = false;
	replay_data.clear();
	comp_data.clear();
	data_position = 0;
	info_offset = 0;
	players.clear();
	params = { 0 };
	decks.clear();
	script_name.clear();
}
void Replay::SkipInfo(){
	if (data_position == 0)
		data_position += info_offset;
}
bool Replay::IsReplaying() const {
	return is_replaying;
}
bool Replay::SaveDeck(size_t index, const wchar_t* filename) {
	if(index >= decks.size())
		return false;
	DeckArray deck = decks[index];
	std::reverse(deck.main.begin(), deck.main.end());
	std::reverse(deck.extra.begin(), deck.extra.end());
	return DeckManager::SaveDeckArray(deck, filename);
}
bool Replay::ReadInfo() {
	int player_count = (pheader.base.flag & REPLAY_TAG) ? 4 : 2;
	for (int i = 0; i < player_count; ++i) {
		std::wstring name;
		if (!ReadName(name))
			return false;
		players.push_back(std::move(name));
	}
	if (!ReadData(&params, sizeof params))
		return false;
	bool is_tag1 = pheader.base.flag & REPLAY_TAG;
	bool is_tag2 = params.duel_flag & DUEL_TAG_MODE;
	if (is_tag1 != is_tag2)
		return false;
	if (pheader.base.flag & REPLAY_SINGLE_MODE) {
		uint16_t slen = Read<uint16_t>();
		char filename[256]{};
		if (slen == 0 || slen > sizeof(filename) - 1)
			return false;
		if (!ReadData(filename, slen))
			return false;
		filename[slen] = 0;
		if (std::strncmp(filename, "./single/", 9))
			return false;
		script_name = filename + 9;
		if (!SingleMode::IsSingleScript(script_name))
			return false;
	}
	else {
		for (int p = 0; p < player_count; ++p) {
			DeckArray deck;
			uint32_t main = Read<uint32_t>();
			if (main > MAINC_MAX)
				return false;
			if (main)
				deck.main.resize(main);
			if (!ReadData(deck.main.data(), main * sizeof(uint32_t)))
				return false;
			uint32_t extra = Read<uint32_t>();
			if (extra > MAINC_MAX)
				return false;
			if (extra)
				deck.extra.resize(extra);
			if (!ReadData(deck.extra.data(), extra * sizeof(uint32_t)))
				return false;
			decks.push_back(deck);
		}
	}
	return true;
}

}
