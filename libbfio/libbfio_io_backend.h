/*
 * File functions that use the IO callbacks of the application when they are set
 * and libcfile otherwise. This file is not a part of the upstream libbfio.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#if !defined( _LIBBFIO_IO_BACKEND_H )
#define _LIBBFIO_IO_BACKEND_H

#include <common.h>
#include <types.h>

#include "libbfio_libcerror.h"
#include "libbfio_libcfile.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The callbacks, see libewf_set_io_backend in libewf.h
 */
typedef struct libbfio_io_backend libbfio_io_backend_t;

struct libbfio_io_backend
{
	int (*file_exists)( const char * );
	int (*file_exists_wide)( const wchar_t * );
	int (*file_create_handle)( const char *, uint32_t, uint32_t, uint32_t, void ** );
	int (*file_create_handle_wide)( const wchar_t *, uint32_t, uint32_t, uint32_t, void ** );
	int (*file_close_handle)( void * );
	int (*file_read)( void *, int64_t, uint8_t *, int32_t, int32_t * );
	int (*file_seek)( void *, int64_t );
	int (*file_write)( void *, const uint8_t *, int32_t, int32_t * );
	int (*file_get_size)( void *, int64_t * );
};

typedef struct libbfio_io_backend_file libbfio_io_backend_file_t;

struct libbfio_io_backend_file
{
	/* The file of libcfile, used when the callbacks were not set when the file was opened
	 */
	libcfile_file_t *file;

	/* The handle returned by the callbacks, NULL when they are not used
	 */
	void *custom_handle;

	/* The callbacks that opened custom_handle
	 */
	libbfio_io_backend_t backend;

	/* The size and the current offset of custom_handle
	 */
	size64_t size;

	off64_t current_offset;
};

int libbfio_io_backend_set(
     const libbfio_io_backend_t *backend,
     libcerror_error_t **error );

int libbfio_io_backend_file_initialize(
     libbfio_io_backend_file_t **file,
     libcerror_error_t **error );

int libbfio_io_backend_file_free(
     libbfio_io_backend_file_t **file,
     libcerror_error_t **error );

int libbfio_io_backend_file_open(
     libbfio_io_backend_file_t *file,
     const char *filename,
     int access_flags,
     libcerror_error_t **error );

int libbfio_io_backend_file_exists(
     const char *filename,
     libcerror_error_t **error );

#if defined( HAVE_WIDE_CHARACTER_TYPE )

int libbfio_io_backend_file_open_wide(
     libbfio_io_backend_file_t *file,
     const wchar_t *filename,
     int access_flags,
     libcerror_error_t **error );

int libbfio_io_backend_file_exists_wide(
     const wchar_t *filename,
     libcerror_error_t **error );

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

int libbfio_io_backend_file_close(
     libbfio_io_backend_file_t *file,
     libcerror_error_t **error );

ssize_t libbfio_io_backend_file_read_buffer(
         libbfio_io_backend_file_t *file,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error );

ssize_t libbfio_io_backend_file_write_buffer(
         libbfio_io_backend_file_t *file,
         const uint8_t *buffer,
         size_t size,
         libcerror_error_t **error );

off64_t libbfio_io_backend_file_seek_offset(
         libbfio_io_backend_file_t *file,
         off64_t offset,
         int whence,
         libcerror_error_t **error );

int libbfio_io_backend_file_is_open(
     libbfio_io_backend_file_t *file,
     libcerror_error_t **error );

int libbfio_io_backend_file_get_size(
     libbfio_io_backend_file_t *file,
     size64_t *size,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBBFIO_IO_BACKEND_H ) */

