/***************************************************************************
 * Copyright (c) 2024 Microsoft Corporation
 * Copyright (c) 2026 Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

/* Portions of this file were generated with AI assistance. */

/* This is a small demo of the high-performance GUIX graphics framework. */

#include <stdio.h>
#include "gx_api.h"
#include "screenshot_to_bitmap_4bpp_resources.h"
#include "screenshot_to_bitmap_4bpp_specifications.h"

#define MAX_PATH_LENGTH 255

#ifdef REGRESSION_TEST_MODE
GX_CHAR bmp_file[] = "test_screenshot_4bpp.bmp";
GX_CHAR golden_bmp_file[] = "screenshot.bmp";
GX_CHAR bmp_file_aligned[] = "test_screenshot_aligned_4bpp.bmp";
GX_CHAR golden_bmp_file_aligned[] = "screenshot_aligned.bmp";
GX_CHAR scroll_wheel_bmp_file[] = "test_scroll_wheel_screenshot_4bpp.bmp";
GX_CHAR scroll_wheel_golden_bmp_file[] = "scroll_wheel_screenshot.bmp";
#else
GX_CHAR bmp_file[] = "screenshot.bmp";
GX_CHAR bmp_file_aligned[] = "screenshot_aligned.bmp";
GX_CHAR scroll_wheel_bmp_file[] = "scroll_wheel_screenshot.bmp";
#endif

/* Define the ThreadX demo thread control block and stack.  */

GX_WINDOW_ROOT    *root;

TX_BYTE_POOL       rotate_pool;

#define            SCRATCHPAD_PIXELS (PRIMARY_X_RESOLUTION * PRIMARY_X_RESOLUTION)
GX_COLOR           scratchpad[SCRATCHPAD_PIXELS];

/* Define prototypes.   */
VOID start_guix(VOID);
extern UINT win32_graphics_driver_setup_4bpp_grayscale(GX_DISPLAY *display);
VOID generate_screen_shot();

int main(int argc, char ** argv)
{
  tx_kernel_enter();
  return(0);
}

VOID *rotate_memory_allocate(ULONG size)
{
    VOID *memptr;

    if (tx_byte_allocate(&rotate_pool, &memptr, size, TX_NO_WAIT) == TX_SUCCESS)
    {
        return memptr;
    }

    return NULL;
}

VOID rotate_memory_free(VOID *mem)
{
    tx_byte_release(mem);
}

VOID tx_application_define(void *first_unused_memory)
{
    /* Create the main demo thread.  */

    /* create byte pool for rotate to use */
    tx_byte_pool_create(&rotate_pool, "scratchpad", scratchpad,
                        SCRATCHPAD_PIXELS * sizeof(GX_COLOR));

    start_guix();
}

VOID start_guix(void)
{
    /* Initialize GUIX.  */
    gx_system_initialize();

    /* install our memory allocator and de-allocator */
    gx_system_memory_allocator_set(rotate_memory_allocate, rotate_memory_free);

    gx_studio_display_configure(PRIMARY, win32_graphics_driver_setup_4bpp_grayscale,
                                LANGUAGE_ENGLISH, PRIMARY_THEME_1, &root);
    /* create the scroll_wheel_screen */
    gx_studio_named_widget_create("scroll_wheel_screen", (GX_WIDGET *) root, GX_NULL);

    /* Show the root window to make it and patients screen visible.  */
    gx_widget_show(root);

    /* start the GUIX thread */
    gx_system_start();
}

void scroll_wheel_value_set(GX_PROMPT *prompt, INT selected_row)
{
    GX_CHAR text[10];
    GX_STRING string;

    gx_utility_ltoa(selected_row, text, 10);
    string.gx_string_ptr = text;
    string.gx_string_length = strnlen(text, sizeof(text));

    gx_prompt_text_set_ext(prompt, &string);
}


/* Override default event processing of scroll wheel screen. */
UINT scroll_wheel_screen_event_handler(GX_WINDOW *window, GX_EVENT *event_ptr)
{

    switch (event_ptr->gx_event_type)
    {
    case GX_SIGNAL(ID_CHECKBOX, GX_EVENT_TOGGLE_ON):
    case GX_SIGNAL(ID_CHECKBOX, GX_EVENT_TOGGLE_OFF):
        generate_screen_shot();
        break;

    default:
        return gx_window_event_process(window, event_ptr);
    }

    return 0;
}

static UINT string_length_get(GX_CONST GX_CHAR* input_string, UINT max_string_length)
{
    UINT length = 0;

    if (input_string)
    {
        /* Traverse the string.  */
        for (length = 0; input_string[length]; length++)
        {
            /* Check if the string length is bigger than the max string length.  */
            if (length >= max_string_length)
            {
                break;
            }
        }
    }

    return length;
}

static int extract_path(char* pathname, char* path)
{
    int len = string_length_get(pathname, MAX_PATH_LENGTH) - 1;

    while (len >= 0)
    {
        if ((pathname[len] == '/') || pathname[len] == '\\')
        {
            memcpy(path, pathname, len + 1);
            len++;
            path[len] = '\0';
            break;
        }
        len--;
    }

    return len;
}

FILE *fp = GX_NULL;
UINT write_data_callback(GX_UBYTE *byte_data, UINT data_count)
{
    if (fp)
    {
        fwrite(byte_data, 1, data_count, fp);
    }

    return GX_SUCCESS;
}

VOID generate_screen_shot()
{
    GX_RECTANGLE size;
    GX_CHAR pathname[MAX_PATH_LENGTH + 1];
    INT len;

    size = scroll_wheel_screen.gx_widget_size;
#ifdef REGRESSION_TEST_MODE
    /* Each build configuration runs its tests in a directory of its own, so
       writing there keeps two configurations from sharing one file.  */
    len = 0;
#else
    len = extract_path(__FILE__, pathname);
#endif
    memcpy(pathname + len, bmp_file, sizeof(bmp_file));
    fp = fopen(pathname, "wb");
    if (!fp)
    {
        printf("Cannot open file: %s\n", pathname);
    }
    gx_utility_canvas_to_bmp(root->gx_window_root_canvas, &size, write_data_callback);
    fclose(fp);

    size.gx_rectangle_right = 606;
    memcpy(pathname + len, bmp_file_aligned, sizeof(bmp_file_aligned));
    fp = fopen(pathname, "wb");
    if (!fp)
    {
        printf("Cannot open file: %s\n", pathname);
    }
    gx_utility_canvas_to_bmp(root->gx_window_root_canvas, &size, write_data_callback);
    fclose(fp);

    size = scroll_wheel_screen.scroll_wheel_screen_month_wheel_1.gx_widget_size;
    memcpy(pathname + len, scroll_wheel_bmp_file, sizeof(scroll_wheel_bmp_file));
    fp = fopen(pathname, "wb");
    if (!fp)
    {
        printf("Cannot open file: %s\n", pathname);
    }
    gx_utility_canvas_to_bmp(root->gx_window_root_canvas, &size, write_data_callback);
    fclose(fp);
}
