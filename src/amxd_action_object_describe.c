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

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>

#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_object.h>

#include "amxd_priv.h"
#include "amxd_object_priv.h"
#include "amxd_assert.h"

static amxd_status_t amxd_descibe_object(amxd_object_t *object,
                                         amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_t *data = NULL;
    uint32_t obj_type = amxd_object_invalid;

    static const char *attr_name[] = {
        "read-only", "persistent", "private", "locked",
    };
    static const char *type_name[] = {
        "root", "singleton", "template", "instance", "mib", "invalid",
    };

    obj_type = amxd_object_get_type(object);
    amxc_var_add_key(cstring_t,
                     retval,
                     "name",
                     amxd_object_get_name(object, AMXD_OBJECT_NAMED));
    amxc_var_add_key(uint32_t, retval, "type_id", obj_type);
    amxc_var_add_key(cstring_t, retval, "type_name", type_name[obj_type]);

    data = amxc_var_add_key(amxc_htable_t, retval, "attributes", NULL);
    for(int i = 0; i <= amxd_oattr_max; i++) {
        amxc_var_add_key(bool,
                         data,
                         attr_name[i],
                         amxd_object_is_attr_set(object, i));
    }

    status = amxd_status_ok;

    return status;
}

static amxd_status_t amxd_describe_params(amxd_object_t *object,
                                          bool include_priv,
                                          amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_t *data = NULL;

    data = amxc_var_add_key(amxc_htable_t, retval, "parameters", NULL);
    amxc_llist_for_each(it, (&object->parameters)) {
        amxd_param_t *param = amxc_llist_it_get_data(it, amxd_param_t, it);
        const char *name = amxd_param_get_name(param);
        amxc_var_t *desc = NULL;
        if(amxd_param_is_attr_set(param, amxd_pattr_private) &&
           !include_priv) {
            continue;
        }

        desc = amxc_var_add_key(amxc_htable_t, data, name, NULL);
        amxd_param_describe(param, desc);
    }

    status = amxd_status_ok;

    return status;
}

static amxd_status_t amxd_describe_funcs(amxd_object_t *object,
                                         bool include_priv,
                                         amxc_var_t * const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_t var_funcs_list;
    const amxc_llist_t *ll_funcs = NULL;
    amxc_var_t *data = NULL;

    amxc_var_init(&var_funcs_list);

    amxd_object_list_functions(object, include_priv, &var_funcs_list);
    ll_funcs = amxc_var_constcast(amxc_llist_t, &var_funcs_list);

    data = amxc_var_add_key(amxc_htable_t, retval, "functions", NULL);
    amxc_llist_for_each(it, ll_funcs) {
        const char *func_name = amxc_var_constcast(cstring_t,
                                                   amxc_var_from_llist_it(it));
        amxd_function_t *func = amxd_object_get_function(object, func_name);
        amxc_var_t *desc = amxc_var_add_key(amxc_htable_t, data, func_name, NULL);
        amxd_function_describe(func, desc);
    }

    status = amxd_status_ok;

    amxc_var_clean(&var_funcs_list);
    return status;
}

amxd_status_t amxd_action_object_describe(amxd_object_t *object,
                                          AMXD_UNUSED amxd_param_t *param,
                                          amxd_action_t reason,
                                          const amxc_var_t * const args,
                                          amxc_var_t * const retval,
                                          AMXD_UNUSED void *priv) {
    amxd_status_t status = amxd_status_unknown_error;
    bool include_priv = false;
    amxc_var_t *temp = NULL;
    static list_parts_t parts[4] = {
        { "parameters", amxd_describe_params},
        { "functions", amxd_describe_funcs},
    };
    when_null(object, exit);
    when_null(retval, exit);

    when_true_status(reason != action_object_describe,
                     exit,
                     status = amxd_status_function_not_implemented);

    temp = amxc_var_get_key(args, "include_priv", AMXC_VAR_FLAG_DEFAULT);
    include_priv = amxc_var_is_null(temp) ? false : amxc_var_dyncast(bool, temp);

    amxc_var_set_type(retval, AMXC_VAR_ID_HTABLE);
    amxd_descibe_object(object, retval);

    for(uint32_t i = 0; i < 2; i++) {
        if(amxd_must_add(args, parts[i].name, object)) {
            status = parts[i].fn(object, include_priv, retval);
            when_failed(status, exit);
        }
    }

    status = amxd_status_ok;

exit:
    return status;
}

amxd_status_t amxd_object_describe(amxd_object_t * const object,
                                   amxc_var_t * const value) {
    amxd_status_t retval = amxd_status_unknown_error;

    when_null(object, exit);
    when_null(value, exit);

    retval = amxd_dm_invoke_action(object,
                                   NULL,
                                   action_object_describe,
                                   NULL,
                                   value);

exit:
    return retval;
}

amxd_status_t amxd_object_describe_params(amxd_object_t * const object,
                                          bool include_priv,
                                          amxc_var_t * const value) {
    amxd_status_t retval = amxd_status_unknown_error;

    when_null(object, exit);
    when_null(value, exit);

    retval = amxd_object_item(object,
                              action_object_describe,
                              include_priv,
                              "parameters",
                              value);

exit:
    return retval;
}

amxd_status_t amxd_object_describe_functions(amxd_object_t * const object,
                                             bool include_priv,
                                             amxc_var_t * const value) {
    amxd_status_t retval = amxd_status_unknown_error;
    when_null(object, exit);
    when_null(value, exit);

    retval = amxd_object_item(object,
                              action_object_describe,
                              include_priv,
                              "functions",
                              value);

exit:
    return retval;
}