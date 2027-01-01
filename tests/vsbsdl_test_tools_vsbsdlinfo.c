/*
 * Tools vsbsdlinfo functions test program
 *
 * Copyright (C) 2023-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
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
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "vsbsdl_test_function_hooks.h"
#include "vsbsdl_test_libcerror.h"
#include "vsbsdl_test_libvsbsdl.h"
#include "vsbsdl_test_macros.h"
#include "vsbsdl_test_memory.h"
#include "vsbsdl_test_rwlock.h"
#include "vsbsdl_test_unused.h"

/* The main function of vsbsdlinfo is renamed so that it can be tested
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
#define wmain vsbsdlinfo_main
#else
#define main vsbsdlinfo_main
#endif

#include "../vsbsdltools/vsbsdlinfo.c"

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
#undef wmain
#else
#undef main
#endif

#if defined( __GNUC__ ) && !defined( LIBVSBSDL_DLL_IMPORT )
#include "../libvsbsdl/libvsbsdl_volume.h"
#endif

#define VSBSDL_TEST_TOOLS_VSBSDLINFO_ERROR_LOG	"vsbsdl_test_tools_vsbsdlinfo_stderr.log"
#define VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE	"vsbsdl_test_tools_vsbsdlinfo.raw"

/* Creates a test image file on disk with a BSD disklabel with 8 partition entries
 * of which only the first one is used, it contains 16 sectors starting at sector 64
 * Returns 1 if successful or -1 on error
 */
static int vsbsdl_test_tools_vsbsdlinfo_create_image(
            size_t volume_offset )
{
	uint8_t image_data[ 1536 ];

	uint8_t *disklabel_data = NULL;
	FILE *file_stream       = NULL;
	size_t write_count      = 0;

	if( volume_offset > 512 )
	{
		return( -1 );
	}
	if( memory_set(
	     image_data,
	     0,
	     sizeof( image_data ) ) == NULL )
	{
		return( -1 );
	}
	disklabel_data = &( image_data[ volume_offset + 512 ] );

	/* The signature at offset 0 and 132
	 */
	disklabel_data[ 0 ] = 0x57;
	disklabel_data[ 1 ] = 0x45;
	disklabel_data[ 2 ] = 0x56;
	disklabel_data[ 3 ] = 0x82;

	disklabel_data[ 132 ] = 0x57;
	disklabel_data[ 133 ] = 0x45;
	disklabel_data[ 134 ] = 0x56;
	disklabel_data[ 135 ] = 0x82;

	/* The number of bytes per sector, number of partition entries and first partition entry
	 */
	disklabel_data[ 41 ]  = 0x02;
	disklabel_data[ 138 ] = 0x08;
	disklabel_data[ 148 ] = 0x10;
	disklabel_data[ 152 ] = 0x40;

	file_stream = file_stream_open(
	               VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	if( file_stream == NULL )
	{
		return( -1 );
	}
	write_count = file_stream_write(
	               file_stream,
	               image_data,
	               sizeof( image_data ) );

	if( file_stream_close(
	     file_stream ) != 0 )
	{
		return( -1 );
	}
	if( write_count != sizeof( image_data ) )
	{
		return( -1 );
	}
	return( 1 );
}

/* Redirects stderr to the error log, which discards its previous contents
 * Returns 1 if successful or -1 on error
 */
static int vsbsdl_test_tools_vsbsdlinfo_redirect_stderr(
            void )
{
	if( freopen(
	     VSBSDL_TEST_TOOLS_VSBSDLINFO_ERROR_LOG,
	     "w",
	     stderr ) == NULL )
	{
		return( -1 );
	}
	return( 1 );
}

/* Determines if the error log contains a specific string
 * Returns 1 if true, 0 if not or -1 on error
 */
static int vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
            const char *string )
{
	char buffer[ 4096 ];

	FILE *file_stream = NULL;
	size_t read_count = 0;

	fflush(
	 stderr );

	file_stream = file_stream_open(
	               VSBSDL_TEST_TOOLS_VSBSDLINFO_ERROR_LOG,
	               FILE_STREAM_OPEN_READ );

	if( file_stream == NULL )
	{
		return( -1 );
	}
	read_count = file_stream_read(
	              file_stream,
	              buffer,
	              sizeof( buffer ) - 1 );

	if( file_stream_close(
	     file_stream ) != 0 )
	{
		return( -1 );
	}
	buffer[ read_count ] = 0;

	if( narrow_string_search_string(
	     buffer,
	     string,
	     read_count ) == NULL )
	{
		return( 0 );
	}
	return( 1 );
}

/* Runs vsbsdlinfo with an optional option, option value and source
 * Returns the exit status of vsbsdlinfo or -1 on error
 */
static int vsbsdl_test_tools_vsbsdlinfo_run(
            const system_character_t *option,
            const system_character_t *option_value,
            const system_character_t *source )
{
	system_character_t *argument_values[ 5 ];

	int argument_count = 0;

	argument_values[ argument_count++ ] = (system_character_t *) _SYSTEM_STRING( "vsbsdlinfo" );

	if( option != NULL )
	{
		argument_values[ argument_count++ ] = (system_character_t *) option;
	}
	if( option_value != NULL )
	{
		argument_values[ argument_count++ ] = (system_character_t *) option_value;
	}
	if( source != NULL )
	{
		argument_values[ argument_count++ ] = (system_character_t *) source;
	}
	argument_values[ argument_count ] = NULL;

	if( vsbsdl_test_tools_vsbsdlinfo_redirect_stderr() != 1 )
	{
		return( -1 );
	}
	/* Reset getopt, the GNU C library requires 0 to also reset its internal state
	 */
#if defined( HAVE_GETOPT ) && defined( __GLIBC__ )
	optind = 0;
#else
	optind = 1;
#endif
	return( vsbsdlinfo_main(
	         argument_count,
	         argument_values ) );
}

/* Tests the main function of vsbsdlinfo
 * Returns 1 if successful or 0 if not
 */
int vsbsdl_test_tools_vsbsdlinfo_main(
     void )
{
	const system_character_t *source = _SYSTEM_STRING( VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE );
	int result                       = 0;

	/* Test regular cases
	 */
	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          _SYSTEM_STRING( "-h" ),
	          NULL,
	          NULL );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          _SYSTEM_STRING( "-V" ),
	          NULL,
	          NULL );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	result = vsbsdl_test_tools_vsbsdlinfo_create_image(
	          0 );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          NULL,
	          NULL,
	          source );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "libcnotify_verbose",
	 libcnotify_verbose,
	 0 );

	VSBSDL_TEST_ASSERT_IS_NULL(
	 "vsbsdlinfo_info_handle",
	 vsbsdlinfo_info_handle );

	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          _SYSTEM_STRING( "-v" ),
	          NULL,
	          source );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "libcnotify_verbose",
	 libcnotify_verbose,
	 1 );

	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          _SYSTEM_STRING( "-o" ),
	          _SYSTEM_STRING( "invalid" ),
	          source );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	result = vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
	          "Unsupported volume offset defaulting to: 0" );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The volume is stored at offset 512, so it is only found with the offset option
	 */
	result = vsbsdl_test_tools_vsbsdlinfo_create_image(
	          512 );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          _SYSTEM_STRING( "-o" ),
	          _SYSTEM_STRING( "512" ),
	          source );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_SUCCESS );

	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          NULL,
	          NULL,
	          source );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	result = vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
	          "Unable to open: " );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	VSBSDL_TEST_ASSERT_IS_NULL(
	 "vsbsdlinfo_info_handle",
	 vsbsdlinfo_info_handle );

	/* Test error cases
	 */
	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          _SYSTEM_STRING( "-Z" ),
	          NULL,
	          NULL );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	result = vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
	          "Invalid argument: -Z" );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = vsbsdl_test_tools_vsbsdlinfo_run(
	          NULL,
	          NULL,
	          NULL );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 EXIT_FAILURE );

	result = vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
	          "Missing source image." );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE );

	return( 1 );

on_error:
	remove(
	 VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE );

	return( 0 );
}

#if defined( HAVE_VSBSDL_TEST_FUNCTION_HOOKS ) && defined( HAVE_VSBSDL_TEST_MEMORY ) && defined( HAVE_VSBSDL_TEST_RWLOCK_HOOK )

/* Tests the main function of vsbsdlinfo with functions that fail
 * Returns 1 if successful or 0 if not
 */
int vsbsdl_test_tools_vsbsdlinfo_main_with_failing_functions(
     void )
{
	/* The failing function and the error message vsbsdlinfo is expected to print
	 */
	struct
	{
		int *attempts_before_fail;
		const char *error_message;

	} test_cases[ 5 ] = {
		{ &vsbsdl_test_setvbuf_attempts_before_fail, "Unable to initialize output settings." },
		{ &vsbsdl_test_malloc_attempts_before_fail, "Unable to initialize info handle." },
		{ &vsbsdl_test_pthread_rwlock_rdlock_attempts_before_fail, "Unable to print partitions information." },
		{ &vsbsdl_test_pthread_rwlock_wrlock_attempts_before_fail, "Unable to close info handle." },
		{ &vsbsdl_test_pthread_rwlock_destroy_attempts_before_fail, "Unable to free info handle." }
	};
	const system_character_t *source = _SYSTEM_STRING( VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE );
	int attempt_number               = 0;
	int found_error_message          = 0;
	int result                       = 0;
	int test_number                  = 0;

	/* Initialize test
	 */
	result = vsbsdl_test_tools_vsbsdlinfo_create_image(
	          0 );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	for( test_number = 0;
	     test_number < 5;
	     test_number++ )
	{
		found_error_message = 0;

		/* Fail successive calls until the one that results in the error message is reached
		 */
		for( attempt_number = 0;
		     ( attempt_number < 32 ) && ( found_error_message == 0 );
		     attempt_number++ )
		{
			*( test_cases[ test_number ].attempts_before_fail ) = attempt_number;

			result = vsbsdl_test_tools_vsbsdlinfo_run(
			          NULL,
			          NULL,
			          source );

			*( test_cases[ test_number ].attempts_before_fail ) = -1;

			found_error_message = vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
			                       test_cases[ test_number ].error_message );

			VSBSDL_TEST_ASSERT_NOT_EQUAL_INT(
			 "found_error_message",
			 found_error_message,
			 -1 );
		}
		VSBSDL_TEST_ASSERT_EQUAL_INT(
		 "found_error_message",
		 found_error_message,
		 1 );

		VSBSDL_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 EXIT_FAILURE );

		VSBSDL_TEST_ASSERT_IS_NULL(
		 "vsbsdlinfo_info_handle",
		 vsbsdlinfo_info_handle );
	}
	remove(
	 VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE );

	return( 1 );

on_error:
	remove(
	 VSBSDL_TEST_TOOLS_VSBSDLINFO_IMAGE );

	return( 0 );
}

#endif /* defined( HAVE_VSBSDL_TEST_FUNCTION_HOOKS ) && defined( HAVE_VSBSDL_TEST_MEMORY ) && defined( HAVE_VSBSDL_TEST_RWLOCK_HOOK ) */

/* Tests the vsbsdlinfo_signal_handler function
 * This closes stdin and therefore must be run last
 * Returns 1 if successful or 0 if not
 */
int vsbsdl_test_tools_vsbsdlinfo_signal_handler(
     void )
{
	libcerror_error_t *error                     = NULL;
	int result                                   = 0;

#if defined( __GNUC__ ) && !defined( LIBVSBSDL_DLL_IMPORT ) && !defined( WINAPI )
	libvsbsdl_internal_volume_t *internal_volume = NULL;
	libvsbsdl_io_handle_t *io_handle             = NULL;
#endif

	/* Test regular cases
	 */
	result = vsbsdl_test_tools_vsbsdlinfo_redirect_stderr();

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = info_handle_initialize(
	          &vsbsdlinfo_info_handle,
	          &error );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	VSBSDL_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	vsbsdlinfo_abort = 0;

	vsbsdlinfo_signal_handler(
	 0 );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "vsbsdlinfo_abort",
	 vsbsdlinfo_abort,
	 1 );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "vsbsdlinfo_info_handle->abort",
	 vsbsdlinfo_info_handle->abort,
	 1 );

	/* Closing an already closed file descriptor is not supported on Windows
	 */
#if !defined( WINAPI )

	/* Test vsbsdlinfo_signal_handler with stdin already closed
	 */
	vsbsdlinfo_signal_handler(
	 0 );

	result = vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
	          "unable to close stdin." );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( __GNUC__ ) && !defined( LIBVSBSDL_DLL_IMPORT )

	/* Test vsbsdlinfo_signal_handler with info_handle_signal_abort failing
	 */
	internal_volume = (libvsbsdl_internal_volume_t *) vsbsdlinfo_info_handle->input_volume;

	io_handle                  = internal_volume->io_handle;
	internal_volume->io_handle = NULL;

	vsbsdlinfo_signal_handler(
	 0 );

	internal_volume->io_handle = io_handle;

	result = vsbsdl_test_tools_vsbsdlinfo_error_log_contains(
	          "unable to signal info handle to abort." );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#endif /* defined( __GNUC__ ) && !defined( LIBVSBSDL_DLL_IMPORT ) */

#endif /* !defined( WINAPI ) */

	result = info_handle_free(
	          &vsbsdlinfo_info_handle,
	          &error );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	VSBSDL_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

#if !defined( WINAPI )

	/* Test vsbsdlinfo_signal_handler without an info handle
	 */
	vsbsdlinfo_abort = 0;

	vsbsdlinfo_signal_handler(
	 0 );

	VSBSDL_TEST_ASSERT_EQUAL_INT(
	 "vsbsdlinfo_abort",
	 vsbsdlinfo_abort,
	 1 );

#endif /* !defined( WINAPI ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( vsbsdlinfo_info_handle != NULL )
	{
		info_handle_free(
		 &vsbsdlinfo_info_handle,
		 NULL );
	}
	return( 0 );
}

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc VSBSDL_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] VSBSDL_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc VSBSDL_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] VSBSDL_TEST_ATTRIBUTE_UNUSED )
#endif
{
	VSBSDL_TEST_UNREFERENCED_PARAMETER( argc )
	VSBSDL_TEST_UNREFERENCED_PARAMETER( argv )

	VSBSDL_TEST_RUN(
	 "vsbsdlinfo_main",
	 vsbsdl_test_tools_vsbsdlinfo_main );

#if defined( HAVE_VSBSDL_TEST_FUNCTION_HOOKS ) && defined( HAVE_VSBSDL_TEST_MEMORY ) && defined( HAVE_VSBSDL_TEST_RWLOCK_HOOK )

	VSBSDL_TEST_RUN(
	 "vsbsdlinfo_main_with_failing_functions",
	 vsbsdl_test_tools_vsbsdlinfo_main_with_failing_functions );

#endif
	VSBSDL_TEST_RUN(
	 "vsbsdlinfo_signal_handler",
	 vsbsdl_test_tools_vsbsdlinfo_signal_handler );

	/* An open file cannot be removed on Windows
	 */
	file_stream_close(
	 stderr );

	remove(
	 VSBSDL_TEST_TOOLS_VSBSDLINFO_ERROR_LOG );

	return( EXIT_SUCCESS );

on_error:
	file_stream_close(
	 stderr );

	remove(
	 VSBSDL_TEST_TOOLS_VSBSDLINFO_ERROR_LOG );

	return( EXIT_FAILURE );
}

