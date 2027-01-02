/* Ordinary scalar-time response adapter reconstructed from the supplied p16
 * DSO. Transport and memory-copy providers remain explicit ABI boundaries.
 */
typedef __UINT32_TYPE__ time_word;
typedef __INT32_TYPE__ time_signed;
typedef __UINT16_TYPE__ time_half;
typedef __INT16_TYPE__ time_signed_half;
typedef __UINT8_TYPE__ time_byte;

extern time_signed bks_scalar_timeutil_send(time_word identifier,
                                           volatile void *request, time_word flags);
extern void *bks_scalar_timeutil_memcpy(volatile void *destination,
                                      const volatile void *source, time_word count);

time_word bks_scalar_get_local_time(volatile time_word *fields,
                                   volatile time_signed *first,
                                   volatile time_signed *second)
    __asm__("_ZN16ScalarTimeUtilIf12getLocalTimeEP2tmPlS2_");

time_word bks_scalar_get_local_time(volatile time_word *fields,
                                   volatile time_signed *first,
                                   volatile time_signed *second)
{
    volatile union {
        time_word words[10];
        time_half halves[20];
        time_byte bytes[40];
    } request;
    volatile union {
        time_byte bytes[6];
        time_signed_half halves[3];
    } tail;

    for (time_word index = 1; index < 10; ++index)
        request.words[index] = 0;
    request.words[0] = 40;
    request.halves[8] = 2;
    if (bks_scalar_timeutil_send(0x0090013d, &request, 0) != 0)
        return 0;

    time_signed status = (time_signed_half)request.halves[9];
    time_word head0 = request.words[5];
    time_word head1 = request.words[6];
    /* Stock also reads the third word while saving the ten-byte head. Its
     * final two bytes overlap the later copy source; retain the volatile read.
     */
    (void)request.words[7];
    bks_scalar_timeutil_memcpy(&tail, &request.bytes[30], 6);
    if (status != 0)
        return 0;

    time_signed first_value = tail.halves[0];
    time_signed second_value = tail.halves[1];
    time_word field0 = (head1 >> 16) & 255;
    time_word field1 = (head1 >> 8) & 255;
    time_word field2 = head1 & 255;
    time_word field3 = head0 >> 24;
    time_word field4 = (head0 >> 16) & 255;
    time_word field5 = head0 & 65535;

    *first = first_value;
    fields[0] = field0;
    fields[5] = field5;
    *second = second_value;
    fields[1] = field1;
    fields[2] = field2;
    fields[3] = field3;
    fields[4] = field4;
    return 1;
}
