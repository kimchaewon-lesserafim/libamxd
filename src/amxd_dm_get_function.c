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
#include <amxc/amxc_common.h>
#include <amxp/amxp_signal.h>

#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_path.h>
#include <amxd/amxd_dm_functions.h>
#include <amxd/amxd_transaction.h>

#include "amxd_priv.h"
#include "amxd_assert.h"
#include "amxd_object_priv.h"
#include "amxd_dm_priv.h"

typedef struct _amxd_get {
    amxd_object_t* base_obj;
    amxc_var_t* response;
    amxc_var_t* args;
} amxd_get_t;

static bool amxd_get_filter(amxd_object_t* const object,
                            AMXD_UNUSED int32_t depth,
                            AMXD_UNUSED void* priv) {
    amxd_object_t* parent = NULL;
    if(amxd_object_get_type(object) == amxd_object_instance) {
        return true;
    }
    parent = amxd_object_get_parent(object);
    if(amxd_object_get_type(parent) == amxd_object_template) {
        return false;
    }
    return true;
}

static void amxd_get_subobject(amxd_object_t* const object,
                               AMXD_UNUSED int32_t depth,
                               void* priv) {
    amxd_get_t* data = (amxd_get_t*) priv;
    amxc_var_t* sub_obj = NULL;
    char* rel_path = NULL;

    when_true(amxd_object_get_type(object) == amxd_object_template, exit);
    rel_path = amxd_object_get_rel_path(object,
                                        data->base_obj,
                                        AMXD_OBJECT_TERMINATE |
                                        AMXD_OBJECT_INDEXED);
    sub_obj = amxc_var_add_key(amxc_htable_t, data->response, rel_path, NULL);
    amxd_dm_invoke_action(object, NULL, action_object_read, data->args, sub_obj);

exit:
    free(rel_path);
}

static amxd_status_t amxd_get_add_subobjects(amxd_object_t* resolved_obj,
                                             amxc_var_t* args,
                                             amxc_var_t* resolved,
                                             int32_t depth
                                             ) {
    amxd_status_t status = amxd_status_ok;
    amxd_get_t response = {
        .base_obj = resolved_obj,
        .response = resolved,
        .args = args
    };

    if(amxd_object_get_type(resolved_obj) == amxd_object_template) {
        amxd_object_for_each(instance, obj_it, resolved_obj) {
            amxd_object_t* obj = amxc_container_of(obj_it, amxd_object_t, it);
            amxd_object_hierarchy_walk(obj,
                                       amxd_direction_down,
                                       amxd_get_filter,
                                       amxd_get_subobject,
                                       depth,
                                       &response);
        }
    } else {
        amxd_object_for_each(child, obj_it, resolved_obj) {
            amxd_object_t* obj = amxc_container_of(obj_it, amxd_object_t, it);
            amxd_object_hierarchy_walk(obj,
                                       amxd_direction_down,
                                       amxd_get_filter,
                                       amxd_get_subobject,
                                       depth,
                                       &response);
        }
    }

    return status;
}

static amxd_status_t amxd_get_fill_response(amxd_dm_t* dm,
                                            amxc_llist_t* paths,
                                            amxc_var_t* args,
                                            amxc_var_t* ret) {
    amxd_status_t status = amxd_status_ok;
    int32_t depth = amxc_var_dyncast(int32_t, GET_ARG(args, "depth"));

    amxc_llist_for_each(it, paths) {
        amxd_object_t* object = NULL;
        amxc_string_t* real_path = amxc_string_from_llist_it(it);
        const char* str_rp = NULL;
        amxc_var_t* resolved = NULL;

        str_rp = amxc_string_get(real_path, 0);
        object = amxd_dm_findf(dm, "%s", str_rp);
        resolved = amxc_var_add_key(amxc_htable_t, ret, str_rp, NULL);
        status = amxd_dm_invoke_action(object,
                                       NULL,
                                       action_object_read,
                                       args,
                                       resolved);
        if(depth > 0) {
            amxd_get_add_subobjects(object, args, resolved, depth - 1);
        }
        when_failed(status, exit);
    }

exit:
    return status;
}

amxd_status_t amxd_object_func_get(amxd_object_t* object,
                                   AMXD_UNUSED amxd_function_t* func,
                                   amxc_var_t* args,
                                   amxc_var_t* ret) {
    amxd_status_t retval = amxd_status_unknown_error;
    amxd_dm_t* dm = amxd_object_get_dm(object);
    const char* rel_path = GET_CHAR(args, "rel_path");
    amxc_var_t* params = GET_ARG(args, "parameters");
    amxd_path_t path;
    const char* object_path = NULL;
    const char* parameter = NULL;
    amxc_llist_t paths;

    amxc_llist_init(&paths);
    amxd_def_funcs_remove_args(args);

    retval = amxd_path_init(&path, rel_path);
    when_failed(retval, exit);
    parameter = amxd_path_get_param(&path);
    object_path = amxd_path_get(&path, AMXD_OBJECT_TERMINATE);
    if((parameter != NULL) && (parameter[0] != 0)) {
        amxc_var_add(cstring_t, params, parameter);
    }

    amxc_var_set_type(ret, AMXC_VAR_ID_HTABLE);
    retval = amxd_object_resolve_pathf(object, &paths, "%s", object_path);
    when_failed(retval, exit);
    retval = amxd_get_fill_response(dm, &paths, args, ret);
    if(amxc_htable_is_empty(amxc_var_constcast(amxc_htable_t, ret))) {
        retval = amxd_status_object_not_found;
    }

exit:
    if(retval != amxd_status_ok) {
        amxc_var_clean(ret);
    }
    amxd_path_clean(&path);
    amxc_llist_clean(&paths, amxc_string_list_it_free);
    return retval;
}
