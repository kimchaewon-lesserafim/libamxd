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
#include "amxd_assert.h"

static amxd_status_t amxd_action_get_values(amxd_object_t* const object,
                                            amxd_dm_access_t access,
                                            uint32_t attrs,
                                            amxc_var_t* const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_set_type(retval, AMXC_VAR_ID_HTABLE);
    amxc_llist_for_each(it, (&object->parameters)) {
        amxd_param_t* param = amxc_llist_it_get_data(it, amxd_param_t, it);
        const char* name = amxd_param_get_name(param);
        uint32_t param_attrs = amxd_param_get_attrs(param);
        amxc_var_t* value = NULL;
        if(!amxd_action_can_add_param(param_attrs,
                                      amxd_object_get_type(object),
                                      access)) {
            continue;
        }
        if(((param_attrs & attrs) == 0) && (attrs != 0)) {
            continue;
        }
        value = amxc_var_add_new_key(retval, name);
        amxd_param_get_value(param, value);
    }

    status = amxd_status_ok;
    return status;
}

static amxd_status_t amxd_action_get_filter_values(amxd_object_t* const object,
                                                   amxd_dm_access_t access,
                                                   const amxc_llist_t* params,
                                                   uint32_t attrs,
                                                   amxc_var_t* const retval) {
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_set_type(retval, AMXC_VAR_ID_HTABLE);
    amxc_llist_for_each(it, params) {
        amxd_param_t* param = NULL;
        amxc_var_t* value = NULL;
        amxc_var_t* param_name = amxc_var_from_llist_it(it);
        const char* name = amxc_var_constcast(cstring_t, param_name);
        uint32_t param_attrs = 0;
        when_null_status(name,
                         exit,
                         status = amxd_status_invalid_function_argument);
        param = amxd_object_get_param_def(object, name);
        param_attrs = amxd_param_get_attrs(param);
        when_null_status(param,
                         exit,
                         status = amxd_status_parameter_not_found);
        if(!amxd_action_can_add_param(param_attrs,
                                      amxd_object_get_type(object),
                                      access)) {
            continue;
        }
        if(((param_attrs & attrs) == 0) && (attrs != 0)) {
            continue;
        }
        value = amxc_var_add_new_key(retval, name);
        amxd_param_get_value(param, value);
    }

    status = amxd_status_ok;

exit:
    return status;
}

amxd_status_t amxd_action_object_read(amxd_object_t* const object,
                                      AMXD_UNUSED amxd_param_t* const p,
                                      amxd_action_t reason,
                                      const amxc_var_t* const args,
                                      amxc_var_t* const retval,
                                      AMXD_UNUSED void* priv) {
    amxd_status_t status = amxd_status_unknown_error;
    const amxc_llist_t* params = NULL;
    amxd_dm_access_t access = amxd_dm_access_public;
    amxc_var_t* temp = NULL;
    uint32_t attrs = 0;

    when_null(object, exit);
    when_null(retval, exit);
    when_true_status(reason != action_object_read,
                     exit,
                     status = amxd_status_function_not_implemented);

    when_true_status(!amxc_var_is_null(args) &&
                     amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE,
                     exit,
                     status = amxd_status_invalid_function_argument);

    attrs = GET_UINT32(args, "attributes");
    temp = GET_ARG(args, "parameters");
    when_true_status(!amxc_var_is_null(temp) &&
                     amxc_var_type_of(temp) != AMXC_VAR_ID_LIST,
                     exit,
                     status = amxd_status_invalid_function_argument);
    params = amxc_var_constcast(amxc_llist_t, temp);
    access = (amxd_dm_access_t) amxc_var_dyncast(uint32_t, GET_ARG(args, "access"));
    when_true_status(!amxd_action_verify_access(object, access),
                     exit,
                     status = amxd_status_object_not_found);

    if(amxc_llist_is_empty(params)) {
        status = amxd_action_get_values(object, access, attrs, retval);
    } else {
        status = amxd_action_get_filter_values(object, access, params, attrs, retval);
    }

exit:
    if(status != amxd_status_ok) {
        amxc_var_clean(retval);
    }
    return status;
}

amxd_status_t amxd_object_get_params(amxd_object_t* const object,
                                     amxc_var_t* const params,
                                     amxd_dm_access_t access) {
    amxd_status_t retval = amxd_status_unknown_error;
    amxc_var_t args;

    amxc_var_init(&args);
    when_null(object, exit);
    when_null(params, exit);

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, &args, "access", access);
    retval = amxd_dm_invoke_action(object,
                                   NULL,
                                   action_object_read,
                                   &args,
                                   params);

exit:
    amxc_var_clean(&args);
    return retval;
}

amxd_status_t amxd_object_get_params_with_attr(amxd_object_t* const object,
                                               amxc_var_t* const params,
                                               uint32_t attrs,
                                               amxd_dm_access_t access) {
    amxd_status_t retval = amxd_status_unknown_error;
    amxc_var_t args;

    amxc_var_init(&args);
    when_null(object, exit);
    when_null(params, exit);

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, &args, "access", access);
    amxc_var_add_key(uint32_t, &args, "attributes", attrs);
    retval = amxd_dm_invoke_action(object,
                                   NULL,
                                   action_object_read,
                                   &args,
                                   params);

exit:
    amxc_var_clean(&args);
    return retval;
}

amxd_status_t amxd_object_get_key_params(amxd_object_t* const object,
                                         amxc_var_t* const params,
                                         amxd_dm_access_t access) {
    return amxd_object_get_params_with_attr(object,
                                            params,
                                            SET_BIT(amxd_pattr_key),
                                            access);
}
