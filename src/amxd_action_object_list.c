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

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>

#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_object.h>

#include "amxd_priv.h"
#include "amxd_object_priv.h"
#include "amxd_assert.h"

static amxd_status_t amxd_action_list_params(amxd_object_t * const object,
                                             bool include_priv,
                                             amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_llist_for_each(it, (&object->parameters)) {
        amxd_param_t *param = amxc_llist_it_get_data(it, amxd_param_t, it);
        const char *name = amxd_param_get_name(param);
        if(amxd_param_is_attr_set(param, amxd_pattr_private) &&
           !include_priv) {
            continue;
        }
        if((object->type == amxd_object_template) &&
           !amxd_param_is_attr_set(param, amxd_pattr_template)) {
            continue;
        }
        amxc_var_add(cstring_t, retval, name);
    }
    status = amxd_status_ok;

    return status;
}

static bool amxd_is_function_in_list(const amxc_llist_t *funcs,
                                     const char *name) {
    bool retval = false;
    amxc_llist_for_each(it, funcs) {
        amxc_var_t *stored = amxc_var_from_llist_it(it);
        if(strcmp(amxc_var_constcast(cstring_t, stored), name) == 0) {
            retval = true;
            break;
        }
    }

    return retval;
}

static void amxd_object_list_functions_impl(const amxd_object_t *object,
                                            bool include_priv,
                                            amxc_var_t * const funcs,
                                            const amxd_object_type_t type) {
    const amxc_llist_t *lfuncs = amxc_var_constcast(amxc_llist_t, funcs);
    amxc_llist_for_each(it, (&object->functions)) {
        amxd_function_t *func = amxc_llist_it_get_data(it, amxd_function_t, it);
        const char *func_name = amxd_function_get_name(func);
        if(!amxd_is_function_in_list(lfuncs, func_name)) {
            if((type == amxd_object_template) &&
               ( func->attr.template == 0)) {
                continue;
            }
            if((type == amxd_object_instance) &&
               ( func->attr.instance == 0)) {
                continue;
            }
            if(amxd_function_is_attr_set(func, amxd_fattr_private) &&
               !include_priv) {
                continue;
            }
            amxc_var_add(cstring_t, funcs, func_name);
        }
    }

    if(amxd_object_get_type(object) == amxd_object_instance) {
        amxd_object_list_functions_impl(amxd_object_get_parent(object),
                                        include_priv,
                                        funcs,
                                        type);
    } else {
        if(amxc_llist_it_is_in_list(&object->derived_from)) {
            amxd_object_t *super = NULL;
            super = amxd_container_of(object->derived_from.llist,
                                      amxd_object_t,
                                      derived_objects);
            amxd_object_list_functions_impl(super, include_priv, funcs, type);
        }
    }
}

static amxd_status_t amxd_action_list_funcs(amxd_object_t * const object,
                                            bool include_priv,
                                            amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxd_object_list_functions_impl(object, include_priv, retval, object->type);
    status = amxd_status_ok;

    return status;
}

static amxd_status_t amxd_action_list_objs(amxd_object_t * const object,
                                           AMXD_UNUSED bool include_priv,
                                           amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_llist_for_each(it, (&object->objects)) {
        amxd_object_t *child = amxc_llist_it_get_data(it, amxd_object_t, it);
        const char *name = amxd_object_get_name(child, AMXD_OBJECT_NAMED);
        amxc_var_add(cstring_t, retval, name);
    }
    status = amxd_status_ok;

    return status;
}

static amxd_status_t amxd_action_list_insts(amxd_object_t * const object,
                                            AMXD_UNUSED bool include_priv,
                                            amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_llist_for_each(it, (&object->instances)) {
        amxd_object_t *inst = amxc_llist_it_get_data(it, amxd_object_t, it);
        amxc_var_t *item = amxc_var_add(amxc_htable_t, retval, NULL);
        const char *name = amxd_object_get_name(inst, AMXD_OBJECT_NAMED);
        uint32_t index = amxd_object_get_index(inst);
        amxc_var_add_key(cstring_t, item, "name", name);
        amxc_var_add_key(uint32_t, item, "index", index);
    }
    status = amxd_status_ok;

    return status;
}

bool AMXD_PRIVATE amxd_must_add(const amxc_var_t * const args,
                                const char *name,
                                amxd_object_t *object) {
    bool retval = false;
    amxc_var_t *arg = amxc_var_get_key(args, name, AMXC_VAR_FLAG_DEFAULT);

    if(amxc_var_is_null(args) ||
       ( amxc_var_dyncast(bool, arg) == true)) {
        retval = true;
    }
    if((strcmp(name, "instances") == 0) &&
       ( amxd_object_get_type(object) != amxd_object_template)) {
        retval = false;
    }

    return retval;
}

amxd_status_t amxd_action_object_list(amxd_object_t * const object,
                                      AMXD_UNUSED amxd_param_t * const p,
                                      amxd_action_t reason,
                                      const amxc_var_t * const args,
                                      amxc_var_t * const retval,
                                      AMXD_UNUSED void *priv) {
    amxd_status_t status = amxd_status_invalid_function_argument;
    bool include_priv = false;
    amxc_var_t *temp = NULL;
    static list_parts_t parts[4] = {
        { "parameters", amxd_action_list_params},
        { "functions", amxd_action_list_funcs},
        { "objects", amxd_action_list_objs},
        { "instances", amxd_action_list_insts},
    };

    when_null(object, exit);
    when_null(retval, exit);
    when_true_status(reason != action_object_list,
                     exit,
                     status = amxd_status_function_not_implemented);

    when_true_status(!amxc_var_is_null(args) &&
                     amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE,
                     exit,
                     status = amxd_status_invalid_function_argument);

    temp = amxc_var_get_key(args, "include_priv", AMXC_VAR_FLAG_DEFAULT);
    include_priv = amxc_var_is_null(temp) ? false : amxc_var_dyncast(bool, temp);

    amxc_var_set_type(retval, AMXC_VAR_ID_HTABLE);
    for(uint32_t i = 0; i < 4; i++) {
        if(amxd_must_add(args, parts[i].name, object)) {
            amxc_var_t *list =
                amxc_var_add_key(amxc_llist_t, retval, parts[i].name, NULL);
            status = parts[i].fn(object, include_priv, list);
            when_failed(status, exit);
        }
    }

exit:
    return status;
}

amxd_status_t amxd_object_list(amxd_object_t * const object,
                               bool include_priv,
                               amxc_var_t * const list) {
    amxd_status_t retval = amxd_status_unknown_error;
    amxc_var_t args;

    amxc_var_init(&args);
    when_null(object, exit);
    when_null(list, exit);

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(bool, &args, "functions", true);
    amxc_var_add_key(bool, &args, "parameters", true);
    amxc_var_add_key(bool, &args, "objects", true);
    amxc_var_add_key(bool, &args, "instances", true);
    amxc_var_add_key(bool, &args, "include_priv", include_priv);
    retval = amxd_dm_invoke_action(object,
                                   NULL,
                                   action_object_list,
                                   &args,
                                   list);

    amxc_var_clean(&args);

exit:
    return retval;
}

amxd_status_t amxd_object_list_params(amxd_object_t * const object,
                                      bool include_priv,
                                      amxc_var_t * const list) {
    amxd_status_t retval = amxd_status_unknown_error;

    when_null(object, exit);
    when_null(list, exit);

    retval = amxd_object_item(object,
                              action_object_list,
                              include_priv,
                              "parameters",
                              list);

exit:
    return retval;
}

amxd_status_t amxd_object_list_functions(amxd_object_t * const object,
                                         bool include_priv,
                                         amxc_var_t * const list) {
    amxd_status_t retval = amxd_status_unknown_error;
    when_null(object, exit);
    when_null(list, exit);

    retval = amxd_object_item(object,
                              action_object_list,
                              include_priv,
                              "functions",
                              list);

exit:
    return retval;
}