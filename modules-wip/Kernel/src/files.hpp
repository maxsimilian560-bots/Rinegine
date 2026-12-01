#pragma once
/**
 * @file
 * @brief Реализация FileLoad/RG_IsFile (файловые утилиты).
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */


#undef RG_HERE_FILE_NAME
#define RG_HERE_FILE_NAME "def/files"
#define RG_ERROR_STRING "E6filenofound"
#define RG_ERROR_WSTRING L"E6filenofound"
namespace Rinegine::Kernel {

	
#ifdef RG_SYS_WINDOWS
	// WString utf8_to_utf16(const Rinegine::Kernel::String& str) {
	// 	if (str.empty()) return {};
	// 	int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), nullptr, 0);
	// 	WString result(size_needed, 0);
	// 	MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), &result[0], size_needed);
	// 	return result;
	// }
	// Rinegine::Kernel::String utf16_to_utf8(const WString& wstr) {
	// 	if (wstr.empty()) return {};
	// 	int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
	// 	Rinegine::Kernel::String result(size_needed, 0);
	// 	WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), &result[0], size_needed, nullptr, nullptr);
	// 	return result;
	// }
#endif
	
	Rinegine::Kernel::String FileLoad(Rinegine::Kernel::String path) {
	
		if (path[0] == '"') {
			path.erase(0, 1);
			path.erase(path.size() - 1, 1);
			rg_cout << Rinegine::Kernel::endl << (path.c_str()) << Rinegine::Kernel::endl;
		}
		Rinegine::Kernel::String text;

		Kernel::Stream file = Kernel::File::open(path.c_str(), static_cast<uint32_t>(Kernel::File::FLAG::READ));

		if (Kernel::Flags::has(file.flags, Kernel::STREAM_ERROR)) return RG_ERROR_STRING;

		char ch;
		while (Kernel::File::read_raw(file.handle, &ch, 1).bytes == 1) {
			text += ch;
		}
		Kernel::File::close(file.handle);
		return text;
	}
	
	
	

		


	bool RG_IsFile(Rinegine::Kernel::String path) {
		Kernel::Stream test = Kernel::File::open(path.c_str(), static_cast<uint32_t>(Kernel::File::FLAG::READ));
		bool ok = !Kernel::Flags::has(test.flags, Kernel::STREAM_ERROR);
		Kernel::File::close(test.handle);
		return ok;
	}

	// namespace Rinegine::Kernel {
	Rinegine::Kernel::String GetTypePath(Rinegine::Kernel::String path) {
		Rinegine::Kernel::String out;
		for (long i = (long)path.size() - 1; i >= 0; i--) {
			if (path[(size_t)i] == '.') {
				for (size_t j = (size_t)i + 1; j < path.size(); j++) {
					out += path[j];
				}
				return out;
			}
		}
		return out;
	}



#ifdef RG_SYS_WINDOWS

	// Win32 FileFinder: eof() возвращает флаг конца обхода (требует проверки на Windows).
	bool FileFinder::eof() { return _eof; }

	FileFindType* FileFinder::init(const String& path) {
		if (!_init) {
			hFindFile = FindFirstFile(path.c_str(), &findFileData);
			if (hFindFile == INVALID_HANDLE_VALUE) {
				_eof = true;
				return nullptr;
			}
			_init = true;
		}
		else {
			RG_LOG_LOCK_ERROR("FileFinder is already initialized");
			if (!FindNextFile(hFindFile, &findFileData)) _eof = true;
		}
		return &findFileData;
	}

	FileFindType* FileFinder::next() {
		if (!_init) {
			RG_LOG_LOCK_ERROR("FileFinder is not initialized");
			return nullptr;
		}
		if (!FindNextFile(hFindFile, &findFileData)) {
			_eof = true;
			return nullptr;
		}
		return &findFileData;
	}

	void FileFinder::close() {
		if (_init) {
			FindClose(hFindFile);
			_init = false;
			_eof = false;
		}
	}

	FileFinder::~FileFinder() {
		close();
	}
	
	
	

	/* 
	bool FileFinder::eof() { return _eof; }

	FileFindType* FileFinder::init(const Rinegine::Kernel::String& path) {
		if (!_init) {
			hFindFile = FindFirstFileA(path.c_str(), &findFileData);
			if (hFindFile == INVALID_HANDLE_VALUE) {
				_eof = true;
				return nullptr;
			}
			_init = true;
		}
		else {
			RG_LOG_LOCK_ERROR("FileFinder is already initialized");
			if (!FindNextFileA(hFindFile, &findFileData)) _eof = true;
		}
		return &findFileData;
	}

	FileFindType* FileFinder::next() {
		if (!_init) {
			RG_LOG_LOCK_ERROR("FileFinder is not initialized");
			return nullptr;
		}
		if (!FindNextFileA(hFindFile, &findFileData)) {
			_eof = true;
			return nullptr;
		}
		return &findFileData;
	}

	void FileFinder::close() {
		if (_init) {
			FindClose(hFindFile);
			_init = false;
			_eof = false;
		}
	}

	FileFinder::~FileFinderA() {
		close();
	}
	
*/

#elif defined(RG_SYS_LINUX)

	

	
	bool FileFinder::eof() { return _eof; }

	FileFindType* FileFinder::init(const Rinegine::Kernel::String& path) {
		if (!_init) {
			dir = opendir(path.c_str());
			if (!dir) {
				_eof = true;
				return nullptr;
			}
			_init = true;
			ent = static_cast<FileFindType*>(readdir(dir));
			if (!ent) {
				_eof = true;
				return nullptr;
			}
			return ent;
		}
		else {
			RG_LOG_LOCK_ERROR("FileFinder is already initialized");
			ent = static_cast<FileFindType*>(readdir(dir));
			if (!ent) _eof = true;
			return ent;
		}
	}

	FileFindType* FileFinder::next() {
		if (!_init) {
			RG_LOG_LOCK_ERROR("FileFinderA is not initialized");
			return nullptr;
		}
		ent = static_cast<FileFindType*>(readdir(dir));
		if (!ent) {
			_eof = true;
			return nullptr;
		}
		return ent;
	}

	void FileFinder::close() {
		if (_init) {
			closedir(dir);
			dir = nullptr;
			ent = nullptr;
			_init = false;
			_eof = false;
		}
	}

	FileFinder::~FileFinder() {
		close();
	}
	

	
	
	

	
#endif
	


	// namespace Rinegine::Kernel {
	// 	namespace File {
			/**
			* Reads the contents of a file character by character and applies a provided lambda function
			* to each character. This is useful for processing large files without loading the entire
			* file into memory.
			*
			* The lambda function should take a `char&` as its parameter, allowing you to modify the
			* character if necessary.
			*
			* The file is automatically closed after reading.
			*
			* Use lamda like [&file_out](char& file_char_in){file_out += file_char_in;}
			*
			* @template lamda
			* @param {Rinegine::Kernel::String} path - The path to the file to be read.
			* @param {function(char&): void} func - A lambda function that processes each character in the file. The character is passed by reference, so it can be modified.
			*
			* @example
			* 
			* 
			* Rinegine::Kernel::String result;
			* Read("example.txt", [&result](char& file_char_in) {
			*     result += file_char_in;
			* });
			*/
	template<typename lamda>
	void Read(Rinegine::Kernel::String path, lamda func) {
		Kernel::Stream file = Kernel::File::open(path.c_str(), static_cast<uint32_t>(Kernel::File::FLAG::READ));
		char temp;
		while (Kernel::File::read_raw(file.handle, &temp, 1).bytes == 1) {
			func(temp);
		}
		Kernel::File::close(file.handle);
	}

	void Write(Rinegine::Kernel::String path, const Rinegine::Kernel::String& in) {
		Kernel::Stream file = Kernel::File::open(path.c_str(), Kernel::File::FLAG::WRITE | Kernel::File::FLAG::CREATE | Kernel::File::FLAG::TRUNC);
		Kernel::File::write_raw(file.handle, in.c_str(), in.size());
		Kernel::File::close(file.handle);
	}

	
	
}