#include "config.h"
#include "file_system.h"
#include "game.h"
#include "data_manager.h"
#include <event2/thread.h>
#include <clocale>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <vector>
#include <physfs.h>
#ifdef _WIN32
#include <WinSock2.h>
#include <windows.h>
#include <shellapi.h>
#else
#include <signal.h>
#endif

#if defined(_WIN32) && (!defined(WDK_NTDDI_VERSION) || (WDK_NTDDI_VERSION < 0x0A000005)) // Redstone 4, Version 1803, Build 17134.
#error "This program requires the Windows 10 SDK version 1803 or above to compile on Windows. Otherwise, non-ASCII characters will not be displayed or processed correctly."
#endif

namespace fs = std::filesystem;

void ClickButton(irr::gui::IGUIElement* btn) {
	irr::SEvent event;
	event.EventType = irr::EET_GUI_EVENT;
	event.GUIEvent.EventType = irr::gui::EGET_BUTTON_CLICKED;
	event.GUIEvent.Caller = btn;
	ygo::mainGame->device->postEventFromUser(event);
}

static int mymain(const std::vector<std::wstring>& wargv) {
	PHYSFS_init(nullptr);
	const int wargc = static_cast<int>(wargv.size());
#ifdef __APPLE__
	ygo::Game::FixMacOSBundleWorkingDirectory();
#endif //__APPLE__
#ifdef _WIN32
	wchar_t exepath[MAX_PATH];
	const DWORD len = GetModuleFileNameW(nullptr, exepath, std::size(exepath));
	if (len == 0 || len >= std::size(exepath))
		return EXIT_FAILURE;
	auto baseDirectory = fs::path(exepath).parent_path();
	ygo::Game::baseDirectory = baseDirectory.wstring();
	if (wargc == 1 || wargc == 2 && (FileUtils::IsExtension(wargv[1], ".ydk") || FileUtils::IsExtension(wargv[1], ".yrp"))) { // open file from explorer
		std::error_code ec{};
		fs::current_path(baseDirectory, ec);
	}
#endif //_WIN32
#ifdef _WIN32
	WORD wVersionRequested;
	WSADATA wsaData;
	wVersionRequested = MAKEWORD(2, 2);
	WSAStartup(wVersionRequested, &wsaData);
	evthread_use_windows_threads();
#else
	evthread_use_pthreads();
	signal(SIGCHLD, SIG_IGN);
#endif //_WIN32
	ygo::Game _game;
	ygo::mainGame = &_game;
	if(!ygo::mainGame->Initialize())
		return EXIT_FAILURE;

	bool keep_on_return = false;
	bool deckCategorySpecified = false;
	for(int i = 1; i < wargc; ++i) {
		if(wargv[i] == L"-e") { // extra database
			++i;
			if(i < wargc) {
				std::string file = BufferIO::EncodeUTF8String(wargv[i]);
				ygo::dataManager.LoadDatabase(file.c_str());
			}
		} else if(wargv[i] == L"-n") { // nickName
			++i;
			if(i < wargc)
				ygo::mainGame->ebNickName->setText(wargv[i].c_str());
		} else if(wargv[i] == L"-h") { // Host address
			++i;
			if(i < wargc)
				ygo::mainGame->ebJoinHost->setText(wargv[i].c_str());
		} else if(wargv[i] == L"-p") { // host Port
			++i;
			if(i < wargc)
				ygo::mainGame->ebJoinPort->setText(wargv[i].c_str());
		} else if(wargv[i] == L"-w") { // host passWord
			++i;
			if(i < wargc)
				ygo::mainGame->ebJoinPass->setText(wargv[i].c_str());
		} else if(wargv[i] == L"-k") { // Keep on return
			ygo::mainGame->exit_on_return = false;
			keep_on_return = true;
		} else if(wargv[i] == L"--deck-category") {
			++i;
			if(i < wargc) {
				deckCategorySpecified = true;
				BufferIO::CopyWideString(wargv[i], ygo::mainGame->gameConf.lastcategory);
			}
		} else if(wargv[i] == L"-d") { // Deck
			++i;
			if(!deckCategorySpecified)
				ygo::mainGame->gameConf.lastcategory[0] = 0;
			if (i < wargc) {
				BufferIO::CopyWideString(wargv[i], ygo::mainGame->gameConf.lastdeck);
			}
			if (i + 1 >= wargc) {
				ygo::mainGame->exit_on_return = !keep_on_return;
				ygo::mainGame->OpenDeckBuilder(false);
			}
		} else if(wargv[i] == L"-c") { // Create host
			ygo::mainGame->exit_on_return = !keep_on_return;
			ygo::mainGame->HideElement(ygo::mainGame->wMainMenu);
			ClickButton(ygo::mainGame->btnHostConfirm);
			break;
		} else if(wargv[i] == L"-j") { // Join host
			ygo::mainGame->exit_on_return = !keep_on_return;
			ygo::mainGame->HideElement(ygo::mainGame->wMainMenu);
			ClickButton(ygo::mainGame->btnJoinHost);
			break;
		} else if(wargv[i] == L"-r") { // Replay
			ygo::mainGame->exit_on_return = !keep_on_return;
			++i;
			if(i < wargc) {
				ygo::mainGame->open_file = true;
				ygo::mainGame->open_file_name = wargv[i];
			}
			ClickButton(ygo::mainGame->btnReplayMode);
			if(ygo::mainGame->open_file)
				ClickButton(ygo::mainGame->btnLoadReplay);
			break;
		} else if(wargv[i] == L"-s") { // Single
			ygo::mainGame->exit_on_return = !keep_on_return;
			++i;
			if(i < wargc) {
				ygo::mainGame->open_file = true;
				ygo::mainGame->open_file_name = wargv[i];
			}
			ClickButton(ygo::mainGame->btnSingleMode);
			if(ygo::mainGame->open_file)
				ClickButton(ygo::mainGame->btnLoadSinglePlay);
			break;
		} else if (i == 1) {
			if (FileUtils::IsExtension(wargv[1], ".ydk")) {
				ygo::mainGame->open_file_name = wargv[1];
				ygo::mainGame->exit_on_return = true;
				ygo::mainGame->OpenDeckBuilder(true);
				break;
			} else if (FileUtils::IsExtension(wargv[1], ".yrp")) {
				ygo::mainGame->open_file = true;
				ygo::mainGame->open_file_name = wargv[1];
				ygo::mainGame->exit_on_return = true;
				ClickButton(ygo::mainGame->btnReplayMode);
				ClickButton(ygo::mainGame->btnLoadReplay);
				break;
			}
		}
	}
	ygo::mainGame->MainLoop();
	PHYSFS_deinit();
#ifdef _WIN32
	WSACleanup();
#else

#endif //_WIN32
	return EXIT_SUCCESS;
}

#ifdef _WIN32

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
	std::setlocale(LC_CTYPE, ".UTF-8");
	int wargc = 0;
	std::unique_ptr<wchar_t*[], void(*)(wchar_t**)> wargv(CommandLineToArgvW(GetCommandLineW(), &wargc), [](wchar_t** raw_ptr) {
		LocalFree(raw_ptr);
	});
	if(!wargv)
		return EXIT_FAILURE;
	return mymain(std::vector<std::wstring>(wargv.get(), wargv.get() + wargc));
}

#else

int main(int argc, char* argv[]) {
#ifdef __APPLE__
	std::setlocale(LC_CTYPE, "UTF-8");
#else
	std::setlocale(LC_CTYPE, "");
#endif
	std::vector<std::wstring> wide_arguments;
	wide_arguments.reserve(argc);
	for(int i = 0; i < argc; ++i)
		wide_arguments.push_back(BufferIO::DecodeUTF8String(argv[i]));
	return mymain(wide_arguments);
}

#endif //_WIN32
