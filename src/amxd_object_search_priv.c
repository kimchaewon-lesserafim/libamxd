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

#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>

#include <amxd/amxd_types.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_expression.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_dm_functions.h>

#include "amxd_priv.h"
#include "amxd_dm_priv.h"
#include "amxd_object_priv.h"
#include "amxd_assert.h"

static amxd_status_t amxd_object_resolve_next(amxd_object_t * const object,
                                              amxc_llist_t *paths,
                                              amxc_llist_it_t *part);

static
amxc_string_split_status_t build_object_path_parts(amxc_llist_t *all,
                                                   amxc_var_t *path_parts) {
    bool quotes = false;
    amxc_string_t path_part;

    amxc_var_set_type(path_parts, AMXC_VAR_ID_LIST);

    amxc_string_init(&path_part, 0);
    amxc_llist_for_each(it, all) {
        amxc_string_t *part = amxc_string_from_llist_it(it);
        const char *txt_part = amxc_string_get(part, 0);
        if(amxc_string_text_length(part) == 1) {
            switch(txt_part[0]) {
            case '"':
            case '\'':
                amxc_string_appendf(&path_part, "%s", txt_part);
                quotes = !quotes;
                break;
            case '*':
                if(!quotes) {
                    amxc_var_add(cstring_t,
                                 path_parts,
                                 amxc_string_get(&path_part, 0));
                    amxc_string_reset(&path_part);
                }
                amxc_string_appendf(&path_part, "%s", txt_part);
                if(!quotes) {
                    amxc_var_add(cstring_t,
                                 path_parts,
                                 amxc_string_get(&path_part, 0));
                    amxc_string_reset(&path_part);
                }
                break;
            case '[':
                if(!quotes) {
                    amxc_var_add(cstring_t,
                                 path_parts,
                                 amxc_string_get(&path_part, 0));
                    amxc_string_reset(&path_part);
                }
                amxc_string_appendf(&path_part, "%s", txt_part);
                break;
            case ']':
                amxc_string_appendf(&path_part, "%s", txt_part);
                if(!quotes) {
                    amxc_var_add(cstring_t,
                                 path_parts,
                                 amxc_string_get(&path_part, 0));
                    amxc_string_reset(&path_part);
                }
                break;
            default:
                amxc_string_appendf(&path_part, "%s", txt_part);
                break;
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

static
int amxd_string_trim_sb(int c) {
    if((c == '[') || (c == ']')) {
        return 1;
    }

    return 0;
}

static
amxd_object_t *amxd_object_find(amxd_object_t * const object,
                                amxc_string_t * const path,
                                amxd_status_t *status) {
    amxc_llist_t parts;
    amxd_object_t *result = object;

    amxc_llist_init(&parts);
    amxc_string_split_to_llist(path, &parts, '.');
    amxc_llist_for_each(it, (&parts)) {
        amxc_string_t *name = amxc_string_from_llist_it(it);
        char *str_name = NULL;
        amxc_string_trim(name, NULL);
        size_t length = amxc_string_text_length(name);
        if(length == 0) {
            continue;
        }
        str_name = amxc_string_take_buffer(name);
        amxd_object_t *child = amxd_object_get_child(result, str_name);
        if(child != NULL) {
            result = child;
        } else {
            if(isdigit(str_name[0]) == 0) {
                result = amxd_object_get_instance(result, str_name, 0);
            } else {
                result = amxd_object_get_instance(result, NULL, atoi(str_name));
            }
        }
        free(str_name);
        when_null(result, exit);
    }

exit:
    if(result == NULL) {
        *status = amxd_status_object_not_found;
    }
    amxc_llist_clean(&parts, amxc_string_list_it_free);
    return result;
}

static
amxd_object_t *amxd_template_find(amxd_object_t * const object,
                                  amxc_string_t * const path,
                                  amxd_status_t *status) {
    amxd_object_t *result = NULL;
    size_t length = amxc_string_text_length(path);
    const char *str_name = amxc_string_get(path, 1);
    int64_t index = 0;
    char *endptr = NULL;

    when_true_status(length == 0,
                     exit,
                     *status = amxd_status_invalid_path);

    index = strtoll(str_name, &endptr, 0);

    if((endptr != str_name) && (*endptr == '\0')) {
        result = amxd_object_get_instance(object, NULL, index);
        if(result == NULL) {
            *status = amxd_status_object_not_found;
        }
        goto exit;
    } else {
        result = amxd_object_get_instance(object, str_name, 0);
        when_true(result != NULL, exit);
        *status = amxd_status_object_not_found;
    }

exit:
    return result;
}

static
amxd_object_t *amxd_template_find_instance(amxd_object_t *templ,
                                           amxc_string_t *str_part,
                                           amxd_status_t *status) {
    amxd_object_t *result = NULL;
    amxd_object_t *tmp = NULL;
    amxp_expr_t expr;

    amxc_string_trimr(str_part, amxd_string_trim_sb);
    tmp = amxd_template_find(templ, str_part, status);
    if(tmp != NULL) {
        result = tmp;
        goto exit;
    }

    if(*status != amxd_status_object_not_found) {
        goto exit;
    }

    if(amxp_expr_init(&expr, amxc_string_get(str_part, 1)) != 0) {
        *status = amxd_status_invalid_path;
        goto exit;
    }

    result = amxd_object_find_instance(templ, &expr);
    if(result == NULL) {
        *status = amxd_status_object_not_found;
        amxp_expr_clean(&expr);
        goto exit;
    }

    tmp = amxd_object_find_next_instance(result, &expr);
    if(tmp != NULL) {
        *status = amxd_status_duplicate;
        result = NULL;
    }

    amxp_expr_clean(&expr);

exit:
    return result;
}

static
amxd_status_t amxd_resolve_add_path_or_continue(amxd_object_t *object,
                                                amxc_llist_t *paths,
                                                amxc_llist_it_t *next) {
    amxd_status_t status = amxd_status_ok;
    if(next == NULL) {
        amxc_string_t *obj_path = NULL;
        char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
        if(path == NULL) {
            status = amxd_status_invalid_path;
            goto exit;
        }
        amxc_string_new(&obj_path, 0);
        amxc_string_push_buffer(obj_path, path, strlen(path) + 1);
        amxc_llist_append(paths, &obj_path->it);
    } else {
        status = amxd_object_resolve_next(object, paths, next);
    }

exit:
    return status;
}

static
amxd_status_t amxd_template_add_all_instances(amxd_object_t *object,
                                              amxc_llist_t *paths,
                                              amxc_llist_it_t *part) {
    amxd_status_t status = amxd_status_ok;
    amxd_object_for_each(instance, it, object) {
        amxd_object_t *instance = amxd_container_of(it, amxd_object_t, it);
        status = amxd_resolve_add_path_or_continue(instance, paths, part->next);
        when_failed(status, exit);
    }

exit:
    return status;
}

static
amxd_status_t amxd_template_add_matching_instances(amxd_object_t *object,
                                                   amxc_llist_t *paths,
                                                   amxc_llist_it_t *part) {
    amxd_status_t status = amxd_status_ok;
    amxc_var_t *var_part = amxc_var_from_llist_it(part);
    amxc_string_t str_part;
    const char *txt_part = amxc_var_constcast(cstring_t, var_part);
    amxd_object_t *tmp = NULL;
    amxp_expr_t expr;

    amxc_string_init(&str_part, 0);
    amxc_string_push_buffer(&str_part, (char *) txt_part, strlen(txt_part) + 1);

    amxc_string_trimr(&str_part, amxd_string_trim_sb);
    tmp = amxd_template_find(object, &str_part, &status);
    if(tmp != NULL) {
        status = amxd_resolve_add_path_or_continue(tmp, paths, part->next);
        goto exit;
    }

    if(status != amxd_status_object_not_found) {
        goto exit;
    }

    if(amxp_expr_init(&expr, txt_part + 1) != 0) {
        status = amxd_status_invalid_path;
        goto exit;
    }

    status = amxd_status_ok;
    object = amxd_object_find_instance(object, &expr);
    while(object != NULL) {
        status = amxd_resolve_add_path_or_continue(object, paths, part->next);
        when_failed_status(status, exit, amxp_expr_clean(&expr));
        object = amxd_object_find_next_instance(object, &expr);
    }

    amxp_expr_clean(&expr);

exit:
    amxc_string_take_buffer(&str_part);
    amxc_string_clean(&str_part);
    return status;
}

static
amxd_status_t amxd_object_resolve_instances(amxd_object_t * const object,
                                            amxc_llist_t *paths,
                                            amxc_llist_it_t *part) {
    amxd_status_t status = amxd_status_ok;
    amxc_var_t *var_part = amxc_var_from_llist_it(part);
    const char *str_part = amxc_var_constcast(cstring_t, var_part);

    if(str_part[0] == '*') {
        status = amxd_template_add_all_instances(object, paths, part);
    } else {
        status = amxd_template_add_matching_instances(object, paths, part);
    }

    return status;
}

static
amxd_status_t amxd_object_resolve_next(amxd_object_t * const object,
                                       amxc_llist_t *paths,
                                       amxc_llist_it_t *part) {
    amxd_status_t status = amxd_status_ok;
    amxd_object_t *result = object;
    amxc_var_t *var_part = NULL;
    const char *str_part = NULL;
    amxc_string_t helper;

    amxc_string_init(&helper, 0);
    var_part = amxc_var_from_llist_it(part);
    str_part = amxc_var_constcast(cstring_t, var_part);

    switch(str_part[0]) {
    case '[':
    case '*':
        if(amxd_object_get_type(object) != amxd_object_template) {
            status = amxd_status_invalid_path;
            goto exit;
        }
        status = amxd_object_resolve_instances(object, paths, part);
        break;
    default:
        amxc_string_push_buffer(&helper, (char *) str_part, strlen(str_part) + 1);
        result = amxd_object_find(result, &helper, &status);
        if(result != NULL) {
            status = amxd_resolve_add_path_or_continue(result, paths, part->next);
        }
        amxc_string_take_buffer(&helper);
        break;
    }

exit:
    return status;
}

amxd_object_t *amxd_object_find_internal(amxd_object_t * const object,
                                         const amxc_string_t * const path) {
    amxd_status_t status = amxd_status_ok;
    amxc_var_t parts;
    amxd_object_t *result = object;
    const amxc_llist_t *lparts = NULL;
    amxc_string_t *str_part = NULL;
    amxd_dm_t *dm = amxd_object_get_dm(object);
    amxc_var_init(&parts);

    when_true_status(amxc_string_split(path,
                                       &parts,
                                       build_object_path_parts,
                                       NULL) != AMXC_STRING_SPLIT_OK,
                     exit,
                     result = NULL; status = amxd_status_invalid_path);
    lparts = amxc_var_constcast(amxc_llist_t, &parts);
    amxc_llist_for_each(it, lparts) {
        amxc_var_t *var = amxc_var_from_llist_it(it);
        str_part = amxc_var_take(amxc_string_t, var);
        const char *part = amxc_string_get(str_part, 0);
        switch(part[0]) {
        case '*':
            status = amxd_status_invalid_path;
            result = NULL;
            break;
        case '[':
            when_true_status(amxd_object_get_type(result) != amxd_object_template,
                             exit,
                             result = NULL; status = amxd_status_invalid_path);
            result = amxd_template_find_instance(result, str_part, &status);
            break;
        default:
            result = amxd_object_find(result, str_part, &status);
            break;
        }

        when_null(result, exit);
        amxc_string_delete(&str_part);
    }

exit:
    amxc_string_delete(&str_part);
    amxc_var_clean(&parts);
    if(dm != NULL) {
        dm->status = status;
    }
    return result;
}

amxd_status_t amxd_object_resolve_internal(amxd_object_t * const object,
                                           amxc_llist_t *paths,
                                           const amxc_string_t * const path) {
    amxd_status_t status = amxd_status_ok;
    amxc_var_t parts;
    amxc_llist_it_t *path_part_it = NULL;
    const amxc_llist_t *lparts = NULL;
    amxc_var_init(&parts);

    when_true_status(amxc_string_split(path,
                                       &parts,
                                       build_object_path_parts,
                                       NULL) != AMXC_STRING_SPLIT_OK,
                     exit,
                     status = amxd_status_invalid_path);

    lparts = amxc_var_constcast(amxc_llist_t, &parts);
    path_part_it = amxc_llist_get_first(lparts);
    when_null(path_part_it, exit);
    status = amxd_object_resolve_next(object, paths, path_part_it);

    if(amxc_llist_is_empty(paths) && (status == amxd_status_ok)) {
        status = amxd_status_object_not_found;
    }
    if(status != amxd_status_ok) {
        amxc_llist_clean(paths, amxc_string_list_it_free);
    }

exit:
    amxc_var_clean(&parts);
    return status;
}
