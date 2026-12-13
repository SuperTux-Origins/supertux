//  SuperTux
//  Copyright (C) 2006 Matthias Braun <matze@braunis.de>
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.

#include "physfs/physfs_sdl.hpp"

#include <assert.h>
#include <physfs.h>
#include <sstream>
#include <string>

#include "util/log.hpp"


namespace {

Sint64 SDLCALL funcSize(void* context)
{
  PHYSFS_file* file = static_cast<PHYSFS_file*>(context);
  return PHYSFS_fileLength(file);
}

Sint64 SDLCALL funcSeek(void* context, Sint64 offset, SDL_IOWhence whence)
{
  PHYSFS_file* file = static_cast<PHYSFS_file*>(context);
  int res;
  switch (whence) {
    case SDL_IO_SEEK_SET:
      res = PHYSFS_seek(file, offset);
      break;
    case SDL_IO_SEEK_CUR:
      res = PHYSFS_seek(file, PHYSFS_tell(file) + offset);
      break;
    case SDL_IO_SEEK_END:
      res = PHYSFS_seek(file, PHYSFS_fileLength(file) + offset);
      break;
    default:
      res = 0; // NOLINT
      assert(false);
      break;
  }
  if (res == 0) {
    log_warning("Error seeking in file: {}", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
    return -1;
  }
  return PHYSFS_tell(file);
}

size_t SDLCALL funcRead(void* context, void* ptr, size_t size, SDL_IOStatus* status)
{
  const auto n = PHYSFS_readBytes(static_cast<PHYSFS_File*>(context), ptr, size);
  if (n <= 0)
    *status = n < 0 ? SDL_IO_STATUS_ERROR : SDL_IO_STATUS_EOF;
  return n < 0 ? 0 : static_cast<size_t>(n);
}

size_t SDLCALL funcWrite(void* context, const void* ptr, size_t size, SDL_IOStatus* status)
{
  const auto n = PHYSFS_writeBytes(static_cast<PHYSFS_File*>(context), ptr, size);
  if (n < 0 || static_cast<size_t>(n) != size)
    *status = SDL_IO_STATUS_ERROR;
  return n < 0 ? 0 : static_cast<size_t>(n);
}

bool SDLCALL funcClose(void* context)
{
  return PHYSFS_close(static_cast<PHYSFS_File*>(context)) != 0;
}

SDL_IOStream* make_stream(PHYSFS_File* file, bool writable)
{
  SDL_IOStreamInterface io;
  SDL_INIT_INTERFACE(&io);
  io.size = funcSize;
  io.seek = funcSeek;
  if (writable)
    io.write = funcWrite;
  else
    io.read = funcRead;
  io.close = funcClose;
  SDL_IOStream* stream = SDL_OpenIO(&io, file);
  if (!stream)
  {
    PHYSFS_close(file);
    throw std::runtime_error(SDL_GetError());
  }
  return stream;
}

} // namespace

SDL_IOStream* get_physfs_stream(std::string const& filename)
{
  // check this as PHYSFS seems to be buggy and still returns a
  // valid pointer in this case
  if (filename.empty()) {
    throw std::runtime_error("Couldn't open file: empty filename");
  }

  // PhysFS paths are relative to mount points; a leading '/' makes lookups fail.
  std::string path = filename;
  while (!path.empty() && path[0] == '/')
    path.erase(path.begin());

  PHYSFS_file* file = static_cast<PHYSFS_file*>(PHYSFS_openRead(path.c_str()));
  if (!file) {
    std::stringstream msg;
    msg << "Couldn't open '" << filename << "': "
        << PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode());
    throw std::runtime_error(msg.str());
  }

  return make_stream(file, false);
}

SDL_IOStream* get_writable_physfs_stream(std::string const& filename)
{
  // check this as PHYSFS seems to be buggy and still returns a
  // valid pointer in this case
  if (filename.empty()) {
    throw std::runtime_error("Couldn't open file: empty filename");
  }

  PHYSFS_file* file = static_cast<PHYSFS_file*>(PHYSFS_openWrite(filename.c_str()));
  if (!file) {
    std::stringstream msg;
    msg << "Couldn't open '" << filename << "' for writing: "
        << PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode());
    throw std::runtime_error(msg.str());
  }

  return make_stream(file, true);
}

/* EOF */
