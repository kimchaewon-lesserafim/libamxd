/****************************************************************************
**
** Copyright (c) 2020 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#include <string.h>
#include <stdlib.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>

#include <amxd/amxd_object.h>

#include "amxd_priv.h"
#include "amxd_object_priv.h"
#include "amxd_assert.h"

static bool amxd_build_path_common(amxc_string_t *path_part, amxc_var_t *path_parts,
                                   const char *token, bool *quotes) {
    bool dot = false;
    switch(token[0]) {
    case '"':
    case '\'':
        amxc_string_appendf(path_part, "%s", token);
        (*quotes) = !(*quotes);
        break;
    case '*':
        if(!(*quotes)) {
            amxc_var_add(cstring_t, path_parts, amxc_string_get(path_part, 0));
            amxc_string_reset(path_part);
        }
        amxc_string_appendf(path_part, "%s", token);
        if(!(*quotes)) {
            amxc_var_add(cstring_t, path_parts, amxc_string_get(path_part, 0));
            amxc_string_reset(path_part);
        }
        break;
    case '[':
        if(!(*quotes)) {
            amxc_var_add(cstring_t, path_parts, amxc_string_get(path_part, 0));
            amxc_string_reset(path_part);
        }
        amxc_string_appendf(path_part, "%s", token);
        break;
    case ']':
        amxc_string_appendf(path_part, "%s", token);
        if(!(*quotes)) {
            amxc_var_add(cstring_t, path_parts, amxc_string_get(path_part, 0));
            amxc_string_reset(path_part);
        }
        break;
    case '.':
        amxc_string_appendf(path_part, "%s", token);
        dot = !(*quotes);
        break;
    default:
        amxc_string_appendf(path_part, "%s", token);
        break;
    }
    return dot;
}

amxc_string_split_status_t amxd_build_search_path_parts(amxc_llist_t *all,
                                                        amxc_var_t *path_parts) {
    bool quotes = false;
    amxc_string_t path_part;

    amxc_var_set_type(path_parts, AMXC_VAR_ID_LIST);

    amxc_string_init(&path_part, 0);
    amxc_llist_for_each(it, all) {
        amxc_string_t *part = amxc_string_from_llist_it(it);
        const char *txt_part = amxc_string_get(part, 0);
        if(amxc_string_text_length(part) == 1) {
            amxd_build_path_common(&path_part, path_parts, txt_part, &quotes);
        } else {
            amxc_string_appendf(&path_part, "%s", txt_part);
        }
    }
    if(amxc_string_text_length(&path_part) > 0) {
        amxc_var_add(cstring_t, path_parts, amxc_string_get(&path_part, 0));
    }
    amxc_string_clean(&path_part);
    return AMXC_STRING_SPLIT_OK;
}

amxc_string_split_status_t amxd_build_path_parts(amxc_llist_t *all,
                                                 amxc_var_t *path_parts) {
    bool quotes = false;
    amxc_string_t path_part;

    amxc_var_set_type(path_parts, AMXC_VAR_ID_LIST);

    amxc_string_init(&path_part, 0);
    amxc_llist_for_each(it, all) {
        amxc_string_t *part = amxc_string_from_llist_it(it);
        const char *txt_part = amxc_string_get(part, 0);
        if(amxc_string_text_length(part) == 1) {
            if(amxd_build_path_common(&path_part, path_parts, txt_part, &quotes)) {
                amxc_var_add(cstring_t, path_parts, amxc_string_get(&path_part, 0));
                amxc_string_reset(&path_part);
            }
        } else {
            amxc_string_appendf(&path_part, "%s", txt_part);
        }
    }
    if(amxc_string_text_length(&path_part) > 0) {
        amxc_var_add(cstring_t, path_parts, amxc_string_get(&path_part, 0));
    }
    amxc_string_clean(&path_part);
    return AMXC_STRING_SPLIT_OK;
}

amxd_status_t amxd_path_split(const char *path,
                              amxc_var_t *path_parts,
                              amxc_string_split_builder_t fn) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_string_t str_path;

    amxc_string_init(&str_path, 0);
    when_null(path_parts, exit);
    amxc_var_set_type(path_parts, AMXC_VAR_ID_LIST);
    when_str_empty_status(path, exit, status = amxd_status_ok);

    if(fn == NULL) {
        fn = amxd_build_path_parts;
    }

    amxc_string_push_buffer(&str_path, (char *) path, strlen(path) + 1);
    if(amxc_string_split(&str_path, path_parts, fn, NULL) != AMXC_STRING_SPLIT_OK) {
        status = amxd_status_invalid_path;
        amxc_var_clean(path_parts);
    } else {
        status = amxd_status_ok;
    }
    amxc_string_take_buffer(&str_path);

exit:
    return status;
}

bool amxd_is_search_path(amxc_var_t *path) {
    bool retval = false;

    when_true(amxc_var_type_of(path) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each(path_part, path) {
        const char *path_str = amxc_var_constcast(cstring_t, path_part);
        switch(path_str[0]) {
        case '*':
        case '[':
            retval = true;
            break;
        }
        if(retval) {
            break;
        }
    }

exit:
    return retval;
}

char *amxd_path_get_fixed(amxc_var_t *path, bool remove) {
    amxc_string_t fixed_part;
    char *fixed = NULL;
    amxc_string_init(&fixed_part, 0);

    when_true(amxc_var_type_of(path) != AMXC_VAR_ID_LIST, exit);

    amxc_var_for_each(path_part, path) {
        int length = 0;
        const char *path_str = amxc_var_constcast(cstring_t, path_part);
        if((path_str[0] == '*') || (path_str[0] == '[')) {
            break;
        }
        length = strlen(path_str);
        if(length == 0) {
            break;
        }
        if(path_str[length - 1] == '.') {
            amxc_string_append(&fixed_part, path_str, strlen(path_str));
            if(remove) {
                amxc_var_delete(&path_part);
            }
        } else {
            break;
        }
    }

exit:
    fixed = amxc_string_take_buffer(&fixed_part);
    amxc_string_clean(&fixed_part);
    return fixed;
}