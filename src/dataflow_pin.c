// Reconstructed DataflowInfraPin control flow for the 32-bit ARM ABI.
typedef unsigned char byte;
typedef unsigned short half;
typedef unsigned word;

// The four property words retain their observed ordering. Their complete
// hardware meanings have not been established.
typedef struct { word fields[4]; } pin_property;
typedef struct {
    word vtable;
    void *sender;
    pin_property target;
    pin_property self;
    word state;
    word connect_reply;
    word disconnect_reply;
    word pending_operation;
} dataflow_pin;

_Static_assert(sizeof(dataflow_pin) == 56, "32-bit pin object required");

extern void dataflow_construct(void *, word);
extern int dataflow_set(void *, const byte *, half);
extern int dataflow_source(void *, word);
extern int dataflow_send_async(void *, word, const byte *);

static void write16(byte *p, half value) {
    p[0] = value;
    p[1] = value >> 8;
}

static void write32(byte *p, word value) {
    for (unsigned i = 0; i < 4; i++) p[i] = value >> (8 * i);
}

static word read32(const byte *p) {
    return (word)p[0] | ((word)p[1] << 8) |
           ((word)p[2] << 16) | ((word)p[3] << 24);
}

static void clear_target(dataflow_pin *pin) {
    pin->target.fields[0] = 0xff;
    pin->target.fields[1] = 0xff;
    pin->target.fields[2] = 0;
    pin->target.fields[3] = 0;
}

static void frame_header(byte *frame, half code, half length, half version) {
    write16(frame, 0x1000);
    write16(frame + 2, code);
    write16(frame + 4, length);
    write16(frame + 6, version);
}

static void frame_property(byte *frame, const pin_property *property) {
    for (unsigned i = 0; i < 4; i++) write32(frame + 4 * i, property->fields[i]);
}

static pin_property read_property(const byte *frame) {
    pin_property property;
    for (unsigned i = 0; i < 4; i++) property.fields[i] = read32(frame + 4 * i);
    return property;
}

static void pair_frame(byte *frame, half code, half length,
                       const pin_property *first, const pin_property *second) {
    frame_header(frame, code, length, 1);
    frame_property(frame + 8, first);
    frame_property(frame + 24, second);
}

static void reply_frame(byte *frame, half code, const dataflow_pin *pin, word result) {
    frame_header(frame, code, 28, 2);
    frame_property(frame + 8, &pin->self);
    write32(frame + 24, result);
}

static int send_frame(dataflow_pin *pin, word destination, word source,
                      const byte *frame, half length) {
    byte object[272];
    dataflow_construct(object, 0);
    dataflow_set(object, frame, length);
    dataflow_source(object, source);
    return dataflow_send_async(pin->sender, destination, object);
}

void dataflow_pin_default(dataflow_pin *pin, word vtable) {
    pin->vtable = vtable;
    pin->sender = (void *)0;
}

void dataflow_pin_construct(dataflow_pin *pin, const pin_property *self,
                            void *sender, word vtable) {
    pin->vtable = vtable;
    pin->sender = sender;
    pin->self = *self;
    clear_target(pin);
    pin->state = 1;
    pin->connect_reply = 0;
    pin->disconnect_reply = 0;
    pin->pending_operation = 0;
}

void dataflow_pin_destroy(dataflow_pin *pin, word vtable) {
    pin->vtable = vtable;
}

int dataflow_pin_check(const dataflow_pin *pin, const pin_property *other) {
    if (other->fields[0] != pin->self.fields[0]) return -23;
    switch (other->fields[1]) {
    case 1: return pin->self.fields[1] == 2 ? 0 : -22;
    case 2: return pin->self.fields[1] == 1 ? 0 : -22;
    case 3: return pin->self.fields[1] == 3 ? 0 : -22;
    default: return -22;
    }
}

void dataflow_pin_state(const dataflow_pin *pin, word *state) {
    *state = pin->state;
}

int dataflow_pin_self(const dataflow_pin *pin, pin_property *property) {
    if (!property) return -21;
    *property = pin->self;
    return 0;
}

int dataflow_pin_target(const dataflow_pin *pin, pin_property *property) {
    if (!property) return -26;
    *property = pin->target;
    return 0;
}

int dataflow_pin_request_connect(dataflow_pin *pin, const byte *request, word reply) {
    if (!reply) return -32;
    pin_property other = read_property(request + 24);
    int result;
    if (pin->state == 0) {
        if (other.fields[0] == pin->target.fields[0] &&
            other.fields[1] == pin->target.fields[1] &&
            other.fields[2] == pin->target.fields[2]) {
            byte frame[44];
            pair_frame(frame, 0x8100, 44, &pin->self, &other);
            write32(frame + 40, 0);
            send_frame(pin, pin->self.fields[3], pin->target.fields[3], frame, 44);
            pin->state = 2;
            pin->pending_operation = 1;
            pin->connect_reply = reply;
            pin->target = other;
            return 0;
        }
        result = -25;
    } else if (pin->state == 2) {
        result = -24;
    } else {
        result = dataflow_pin_check(pin, &other);
        if (!result) {
            byte frame[40];
            pair_frame(frame, 0x100, 40, &pin->self, &other);
            send_frame(pin, other.fields[3], pin->self.fields[3], frame, 40);
            pin->state = 2;
            pin->pending_operation = 1;
            pin->connect_reply = reply;
            pin->target = other;
            return 0;
        }
    }
    byte frame[28];
    reply_frame(frame, 0x8001, pin, (word)result);
    send_frame(pin, reply, pin->self.fields[3], frame, 28);
    return result;
}

int dataflow_pin_connect(dataflow_pin *pin, const byte *request) {
    pin_property other = read_property(request + 8);
    int result;
    if (pin->state == 0) result = -25;
    else if (pin->state == 2) result = -24;
    else result = dataflow_pin_check(pin, &other);
    byte frame[44];
    pair_frame(frame, 0x8100, 44, &other, &pin->self);
    write32(frame + 40, (word)result);
    send_frame(pin, other.fields[3], pin->self.fields[3], frame, 44);
    if (!result) {
        pin->target = other;
        pin->state = 0;
    }
    return result;
}

int dataflow_pin_connect_complete(dataflow_pin *pin, const byte *response) {
    word result = read32(response + 40);
    if (result) clear_target(pin);
    pin->state = 0;
    pin->pending_operation = 0;
    byte frame[28];
    reply_frame(frame, 0x8001, pin, result);
    if (pin->connect_reply) {
        send_frame(pin, pin->connect_reply, pin->self.fields[3], frame, 28);
    } else result = 0xffff;
    pin->connect_reply = 0;
    return (int)result;
}

int dataflow_pin_request_disconnect(dataflow_pin *pin, const byte *request, word reply) {
    (void)request;
    if (!reply) return -32;
    int result;
    if (pin->state == 1) result = -26;
    else if (pin->state == 2) result = -24;
    else {
        byte frame[40];
        pair_frame(frame, 0x101, 40, &pin->self, &pin->target);
        send_frame(pin, pin->target.fields[3], pin->self.fields[3], frame, 40);
        pin->disconnect_reply = reply;
        pin->state = 2;
        pin->pending_operation = 2;
        return 0;
    }
    byte frame[28];
    reply_frame(frame, 0x8002, pin, (word)result);
    send_frame(pin, reply, pin->self.fields[3], frame, 28);
    return result;
}

int dataflow_pin_disconnect(dataflow_pin *pin, const byte *request) {
    int result = 0;
    if (pin->state == 1) result = -26;
    else if (pin->state == 2 && pin->pending_operation == 1) result = -24;
    pin_property other = read_property(request + 8);
    byte frame[44];
    pair_frame(frame, 0x8101, 44, &other, &pin->self);
    write32(frame + 40, (word)result);
    send_frame(pin, other.fields[3], pin->self.fields[3], frame, 44);
    if (!result && pin->state == 0) {
        pin->state = 1;
        pin->pending_operation = 0;
        clear_target(pin);
    }
    return result;
}

int dataflow_pin_disconnect_complete(dataflow_pin *pin, const byte *response) {
    word result = read32(response + 40);
    if (!result) {
        pin->state = 1;
        clear_target(pin);
    } else pin->state = 0;
    pin->pending_operation = 0;
    byte frame[28];
    reply_frame(frame, 0x8002, pin, result);
    if (pin->disconnect_reply) {
        send_frame(pin, pin->disconnect_reply, pin->self.fields[3], frame, 28);
    } else result = 0xffff;
    pin->disconnect_reply = 0;
    return (int)result;
}

int dataflow_pin_send(dataflow_pin *pin, word value, half size, word extra) {
    if (pin->state == 1) return -26;
    if (pin->state == 2) return -24;
    if (pin->self.fields[1] == 1) return -22;
    byte frame[52];
    pair_frame(frame, 0x102, 52, &pin->self, &pin->target);
    write32(frame + 40, value);
    write16(frame + 44, size);
    write16(frame + 46, 0);
    write32(frame + 48, extra);
    return send_frame(pin, pin->target.fields[3], pin->self.fields[3], frame, 52);
}

int dataflow_pin_send_complete(dataflow_pin *pin, int result) {
    if (pin->state == 1) return -26;
    if (pin->state == 2) return -24;
    if (pin->self.fields[1] == 2) return -22;
    byte frame[44];
    pair_frame(frame, 0x8102, 44, &pin->target, &pin->self);
    write32(frame + 40, (word)result);
    return send_frame(pin, pin->target.fields[3], pin->self.fields[3], frame, 44);
}
