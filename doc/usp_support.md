# Ambiorix USP Support

## Naming

See [TR-106](https://www.broadband-forum.org/technical/download/TR-106_Amendment-8.pdf) Section 3

- Names MUST be treated as case sensitive
- Each name MUST start with a letter or underscore
- Subsequent characters MUST be letters, digits, underscores or hypens

This for all nodes (=objects, parameters, methods)

This can be supported by the Ambiorix data model implementation.
=> needs modification in function `amxd_name_is_valid` (amxd_common.c)

## Data models

See [TR-369](https://www.broadband-forum.org/download/TR-369.pdf) Section 4.2.1

### Instantiated Data Model

When creating a data model with the Ambiorix data model library, you create the instantiated data model.

### Supported Data Model

Not supported. Is this needed? (to be investigated)

### Objects

Objects are defined by their:

- sub-objects
- parameters
- events
- commands (=methods)

The Ambiorix data model implementation currently supports:

- sub-objects
- parameters
- methods (=commands)

But does not keep track of events that are supported by the object(s).
This can be added.

#### Single Instance Objects

single instance objects are supported (singletons)

#### Multi Instance Objects

multi instance are supported (template objectS)

- create (add) and delete is supported
- Instance identifier is supported (index)
- Ambiorix Extra - instance name

Not supported:

- Key parameters & Aliases

- Key parameters can be added using a new parameter attribute 'amxd_pattr_key`
- Aliases can be added as string parameter (fixed name `Alias`)

### Parameters

- read operation is supported (get)
- update operation is supported (set)
- Some data types are supported:
  - integers (int32, int64, uint32, uint64)
  - strings
  - timestamps (datetime)
  - bool
  - csv string (comma separated lists) See  [TR-106](https://www.broadband-forum.org/technical/download/TR-106_Amendment-8.pdf) Section 3.2.2
  - double

Not supported `data types`

- Referecence string [TR-106](https://www.broadband-forum.org/technical/download/TR-106_Amendment-8.pdf) Section 3.2.3
  
  
### Events

- Definig events is not supported, but can be added.
- Sending events is supported.

## Path Names

Not fully supported as described in [TR-369](https://www.broadband-forum.org/download/TR-369.pdf) Section 4.2.2

1. Object path -> not fully supported, but is feasible
  - When path ends with '.' it is pointing to an object (not supported)
  
2. Object instance path -> not fully supported, but it is feasible
  - When path ends with '.' it is pointing to an object (not supported)
  - Only indexes allowed (instance identifiers)

3. Parameter paths -> not supported
  - Object path and parameter is always separated, but when applying the end with `.` rule it is feasible

4. Command path -> not supported

5. Event path -> not supported

6. Search path -> not supported

### Relative Paths

- Is supported for objects only as the other paths (parameters, events, commands) are not supported 

#### Instance addressing (instance identifiers)

- Addressing by instance number is supported (index)
- Addressing by unique key is not supported 


## Searching

Not supported.
[TR-369](https://www.broadband-forum.org/download/TR-369.pdf) Section 4.2.3

## Other Path Decorators

Not supported.
[TR-369](https://www.broadband-forum.org/download/TR-369.pdf) Section 4.2.4

 
