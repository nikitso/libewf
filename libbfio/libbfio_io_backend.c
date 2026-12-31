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

#include <common.h>
#include <file_stream.h>
#include <memory.h>
#include <types.h>

#include "libbfio_definitions.h"
#include "libbfio_io_backend.h"
#include "libbfio_libcerror.h"
#include "libbfio_libcfile.h"

/* The flags passed to the create handle callbacks have the values of the Windows API on every platform
 */
#define LIBBFIO_IO_BACKEND_GENERIC_READ		0x80000000UL
#define LIBBFIO_IO_BACKEND_GENERIC_WRITE	0x40000000UL
#define LIBBFIO_IO_BACKEND_FILE_SHARE_READ	0x00000001UL
#define LIBBFIO_IO_BACKEND_FILE_SHARE_WRITE	0x00000002UL
#define LIBBFIO_IO_BACKEND_CREATE_ALWAYS	2
#define LIBBFIO_IO_BACKEND_OPEN_EXISTING	3
#define LIBBFIO_IO_BACKEND_OPEN_ALWAYS		4

/* The callbacks of the application, all members are NULL when they are not set
 */
static libbfio_io_backend_t libbfio_io_backend_current;

/* Sets the callbacks used for the files opened after this call
 * Either all callbacks must be set, or none to use libcfile again
 * This function is not multi-thread safe
 * Returns 1 if successful or -1 on error
 */
int libbfio_io_backend_set(
     const libbfio_io_backend_t *backend,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_set";
	int number_of_values  = 0;

	if( backend == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid backend.",
		 function );

		return( -1 );
	}
	number_of_values = ( backend->file_exists != NULL )
	                 + ( backend->file_exists_wide != NULL )
	                 + ( backend->file_create_handle != NULL )
	                 + ( backend->file_create_handle_wide != NULL )
	                 + ( backend->file_close_handle != NULL )
	                 + ( backend->file_read != NULL )
	                 + ( backend->file_seek != NULL )
	                 + ( backend->file_write != NULL )
	                 + ( backend->file_get_size != NULL );

	if( ( number_of_values != 0 )
	 && ( number_of_values != 9 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid backend - some of the callbacks are missing.",
		 function );

		return( -1 );
	}
	libbfio_io_backend_current = *backend;

	return( 1 );
}

/* Creates a file
 * Make sure the value file is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libbfio_io_backend_file_initialize(
     libbfio_io_backend_file_t **file,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_initialize";

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( *file != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid file value already set.",
		 function );

		return( -1 );
	}
	*file = memory_allocate_structure(
	         libbfio_io_backend_file_t );

	if( *file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create file.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *file,
	     0,
	     sizeof( libbfio_io_backend_file_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear file.",
		 function );

		memory_free(
		 *file );

		*file = NULL;

		return( -1 );
	}
	if( libcfile_file_initialize(
	     &( ( *file )->file ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create libcfile file.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *file != NULL )
	{
		memory_free(
		 *file );

		*file = NULL;
	}
	return( -1 );
}

/* Frees a file, closes it when it is open
 * Returns 1 if successful or -1 on error
 */
int libbfio_io_backend_file_free(
     libbfio_io_backend_file_t **file,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_free";
	int result            = 1;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( *file != NULL )
	{
		if( ( *file )->custom_handle != NULL )
		{
			if( libbfio_io_backend_file_close(
			     *file,
			     error ) != 0 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_CLOSE_FAILED,
				 "%s: unable to close file.",
				 function );

				result = -1;
			}
		}
		if( libcfile_file_free(
		     &( ( *file )->file ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free libcfile file.",
			 function );

			result = -1;
		}
		memory_free(
		 *file );

		*file = NULL;
	}
	return( result );
}

/* Determines the flags for the create handle callbacks
 * Returns 1 if successful or -1 on error
 */
static int libbfio_io_backend_get_create_flags(
            int access_flags,
            uint32_t *desired_access,
            uint32_t *share_mode,
            uint32_t *creation_disposition,
            libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_get_create_flags";

	*desired_access       = 0;
	*share_mode           = LIBBFIO_IO_BACKEND_FILE_SHARE_READ;
	*creation_disposition = LIBBFIO_IO_BACKEND_OPEN_ALWAYS;

	if( ( access_flags & LIBCFILE_ACCESS_FLAG_READ ) != 0 )
	{
		*desired_access |= LIBBFIO_IO_BACKEND_GENERIC_READ;
	}
	if( ( access_flags & LIBCFILE_ACCESS_FLAG_WRITE ) != 0 )
	{
		*desired_access |= LIBBFIO_IO_BACKEND_GENERIC_WRITE;

		if( ( access_flags & LIBCFILE_ACCESS_FLAG_TRUNCATE ) != 0 )
		{
			*creation_disposition = LIBBFIO_IO_BACKEND_CREATE_ALWAYS;
		}
	}
	else if( *desired_access != 0 )
	{
		/* Allow to read files that are being written
		 */
		*share_mode          |= LIBBFIO_IO_BACKEND_FILE_SHARE_WRITE;
		*creation_disposition = LIBBFIO_IO_BACKEND_OPEN_EXISTING;
	}
	if( *desired_access == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported access flags: 0x%02x.",
		 function,
		 access_flags );

		return( -1 );
	}
	return( 1 );
}

/* Initializes the file after the create handle callback returned a handle
 * Returns 1 if successful or -1 on error
 */
static int libbfio_io_backend_file_set_custom_handle(
            libbfio_io_backend_file_t *file,
            void *custom_handle,
            libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_set_custom_handle";
	int64_t size          = 0;

	if( ( libbfio_io_backend_current.file_get_size(
	       custom_handle,
	       &size ) != 1 )
	 || ( size < 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_READ_FAILED,
		 "%s: unable to retrieve size.",
		 function );

		libbfio_io_backend_current.file_close_handle(
		 custom_handle );

		return( -1 );
	}
	file->custom_handle  = custom_handle;
	file->backend        = libbfio_io_backend_current;
	file->size           = (size64_t) size;
	file->current_offset = 0;

	return( 1 );
}

/* Opens a file
 * Returns 1 if successful or -1 on error
 */
int libbfio_io_backend_file_open(
     libbfio_io_backend_file_t *file,
     const char *filename,
     int access_flags,
     libcerror_error_t **error )
{
	void *custom_handle           = NULL;
	static char *function         = "libbfio_io_backend_file_open";
	uint32_t creation_disposition = 0;
	uint32_t desired_access       = 0;
	uint32_t share_mode           = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( libbfio_io_backend_current.file_create_handle == NULL )
	{
		return( libcfile_file_open(
		         file->file,
		         filename,
		         access_flags,
		         error ) );
	}
	if( filename == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid filename.",
		 function );

		return( -1 );
	}
	if( file->custom_handle != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid file - handle value already set.",
		 function );

		return( -1 );
	}
	if( libbfio_io_backend_get_create_flags(
	     access_flags,
	     &desired_access,
	     &share_mode,
	     &creation_disposition,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine create flags.",
		 function );

		return( -1 );
	}
	if( ( libbfio_io_backend_current.file_create_handle(
	       filename,
	       desired_access,
	       share_mode,
	       creation_disposition,
	       &custom_handle ) != 1 )
	 || ( custom_handle == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file.",
		 function );

		return( -1 );
	}
	return( libbfio_io_backend_file_set_custom_handle(
	         file,
	         custom_handle,
	         error ) );
}

/* Determines if a file exists
 * Returns 1 if the file exists, 0 if not or -1 on error
 */
int libbfio_io_backend_file_exists(
     const char *filename,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_exists";

	if( libbfio_io_backend_current.file_exists == NULL )
	{
		return( libcfile_file_exists(
		         filename,
		         error ) );
	}
	if( filename == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid filename.",
		 function );

		return( -1 );
	}
	return( libbfio_io_backend_current.file_exists(
	         filename ) );
}

#if defined( HAVE_WIDE_CHARACTER_TYPE )

/* Opens a file
 * Returns 1 if successful or -1 on error
 */
int libbfio_io_backend_file_open_wide(
     libbfio_io_backend_file_t *file,
     const wchar_t *filename,
     int access_flags,
     libcerror_error_t **error )
{
	void *custom_handle           = NULL;
	static char *function         = "libbfio_io_backend_file_open_wide";
	uint32_t creation_disposition = 0;
	uint32_t desired_access       = 0;
	uint32_t share_mode           = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( libbfio_io_backend_current.file_create_handle_wide == NULL )
	{
		return( libcfile_file_open_wide(
		         file->file,
		         filename,
		         access_flags,
		         error ) );
	}
	if( filename == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid filename.",
		 function );

		return( -1 );
	}
	if( file->custom_handle != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid file - handle value already set.",
		 function );

		return( -1 );
	}
	if( libbfio_io_backend_get_create_flags(
	     access_flags,
	     &desired_access,
	     &share_mode,
	     &creation_disposition,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine create flags.",
		 function );

		return( -1 );
	}
	if( ( libbfio_io_backend_current.file_create_handle_wide(
	       filename,
	       desired_access,
	       share_mode,
	       creation_disposition,
	       &custom_handle ) != 1 )
	 || ( custom_handle == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file.",
		 function );

		return( -1 );
	}
	return( libbfio_io_backend_file_set_custom_handle(
	         file,
	         custom_handle,
	         error ) );
}

/* Determines if a file exists
 * Returns 1 if the file exists, 0 if not or -1 on error
 */
int libbfio_io_backend_file_exists_wide(
     const wchar_t *filename,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_exists_wide";

	if( libbfio_io_backend_current.file_exists_wide == NULL )
	{
		return( libcfile_file_exists_wide(
		         filename,
		         error ) );
	}
	if( filename == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid filename.",
		 function );

		return( -1 );
	}
	return( libbfio_io_backend_current.file_exists_wide(
	         filename ) );
}

#endif /* defined( HAVE_WIDE_CHARACTER_TYPE ) */

/* Closes a file
 * Returns 0 if successful or -1 on error
 */
int libbfio_io_backend_file_close(
     libbfio_io_backend_file_t *file,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_close";
	void *custom_handle   = NULL;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( file->custom_handle == NULL )
	{
		return( libcfile_file_close(
		         file->file,
		         error ) );
	}
	custom_handle = file->custom_handle;

	file->custom_handle  = NULL;
	file->size           = 0;
	file->current_offset = 0;

	if( file->backend.file_close_handle(
	     custom_handle ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "%s: unable to close file.",
		 function );

		return( -1 );
	}
	return( 0 );
}

/* Reads a buffer from the file at the current offset
 * Returns the number of bytes read if successful or -1 on error
 */
ssize_t libbfio_io_backend_file_read_buffer(
         libbfio_io_backend_file_t *file,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_read_buffer";
	int32_t read_count     = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( file->custom_handle == NULL )
	{
		return( libcfile_file_read_buffer(
		         file->file,
		         buffer,
		         size,
		         error ) );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( size > (size_t) INT32_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( size == 0 )
	 || ( (size64_t) file->current_offset >= file->size ) )
	{
		return( 0 );
	}
	if( (size64_t) size > ( file->size - file->current_offset ) )
	{
		size = (size_t) ( file->size - file->current_offset );
	}
	if( ( file->backend.file_read(
	       file->custom_handle,
	       (int64_t) file->current_offset,
	       buffer,
	       (int32_t) size,
	       &read_count ) != 1 )
	 || ( read_count < 0 )
	 || ( (size_t) read_count > size ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_READ_FAILED,
		 "%s: unable to read from file.",
		 function );

		return( -1 );
	}
	file->current_offset += read_count;

	return( (ssize_t) read_count );
}

/* Writes a buffer to the file at the current offset
 * Returns the number of bytes written if successful or -1 on error
 */
ssize_t libbfio_io_backend_file_write_buffer(
         libbfio_io_backend_file_t *file,
         const uint8_t *buffer,
         size_t size,
         libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_write_buffer";
	int32_t write_count    = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( file->custom_handle == NULL )
	{
		return( libcfile_file_write_buffer(
		         file->file,
		         buffer,
		         size,
		         error ) );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( size > (size_t) INT32_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( file->backend.file_write(
	       file->custom_handle,
	       buffer,
	       (int32_t) size,
	       &write_count ) != 1 )
	 || ( write_count < 0 )
	 || ( (size_t) write_count > size ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write to file.",
		 function );

		return( -1 );
	}
	file->current_offset += write_count;

	if( (size64_t) file->current_offset > file->size )
	{
		file->size = (size64_t) file->current_offset;
	}
	return( (ssize_t) write_count );
}

/* Seeks a certain offset within the file
 * Returns the offset if the seek is successful or -1 on error
 */
off64_t libbfio_io_backend_file_seek_offset(
         libbfio_io_backend_file_t *file,
         off64_t offset,
         int whence,
         libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_seek_offset";

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( file->custom_handle == NULL )
	{
		return( libcfile_file_seek_offset(
		         file->file,
		         offset,
		         whence,
		         error ) );
	}
	if( ( whence != SEEK_CUR )
	 && ( whence != SEEK_END )
	 && ( whence != SEEK_SET ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported whence.",
		 function );

		return( -1 );
	}
	if( whence == SEEK_CUR )
	{
		offset += file->current_offset;
	}
	else if( whence == SEEK_END )
	{
		offset += (off64_t) file->size;
	}
	if( offset < 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid offset value out of bounds.",
		 function );

		return( -1 );
	}
	if( file->backend.file_seek(
	     file->custom_handle,
	     (int64_t) offset ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_SEEK_FAILED,
		 "%s: unable to seek offset in file.",
		 function );

		return( -1 );
	}
	file->current_offset = offset;

	return( offset );
}

/* Checks if the file is open
 * Returns 1 if open, 0 if not or -1 on error
 */
int libbfio_io_backend_file_is_open(
     libbfio_io_backend_file_t *file,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_is_open";

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( file->custom_handle != NULL )
	{
		return( 1 );
	}
	return( libcfile_file_is_open(
	         file->file,
	         error ) );
}

/* Retrieves the size of the file
 * Returns 1 if successful or -1 on error
 */
int libbfio_io_backend_file_get_size(
     libbfio_io_backend_file_t *file,
     size64_t *size,
     libcerror_error_t **error )
{
	static char *function = "libbfio_io_backend_file_get_size";

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( file->custom_handle == NULL )
	{
		return( libcfile_file_get_size(
		         file->file,
		         size,
		         error ) );
	}
	if( size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid size.",
		 function );

		return( -1 );
	}
	*size = file->size;

	return( 1 );
}

