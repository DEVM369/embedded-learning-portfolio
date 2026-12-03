#include "board.h"
#include "frame.h"
#include "stm32f1xx.h"

static void wait_bits(volatile uint32_t *reg, uint32_t mask, bool set, const char *why)
{
    for (unsigned n = 0; n < 1000000; ++n) {
        if (((*reg & mask) != 0u) == set) { return; }
    }
    stop_with_error(why);
}

static void can_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPBEN;
    (void)RCC->APB2ENR;
    AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_CAN_REMAP) | AFIO_MAPR_CAN_REMAP_REMAP2;
    /* PB8 RX is a pulled-up input, PB9 TX an alternate-function push-pull output. */
    GPIOB->BSRR = 1u << 8;
    GPIOB->CRH = (GPIOB->CRH & ~0xffu) | 0xb8u;
    CAN1->MCR = CAN_MCR_INRQ | CAN_MCR_NART;
    wait_bits(&CAN1->MSR, CAN_MSR_INAK, true, "CAN entering init");
    /* 36 MHz / (36 * (1 + 3 + 6)) = 100 kbit/s. Fields encode value minus one. */
    CAN1->BTR = CAN_BTR_SILM | CAN_BTR_LBKM | (5u << 20) | (2u << 16) | 35u;
    CAN1->FMR |= CAN_FMR_FINIT;
    CAN1->FA1R &= ~1u;
    CAN1->FM1R &= ~1u;
    CAN1->FS1R |= 1u;
    CAN1->FFA1R &= ~1u;
    CAN1->sFilterRegister[0].FR1 = 0;
    CAN1->sFilterRegister[0].FR2 = 0;
    CAN1->FA1R |= 1u;
    CAN1->FMR &= ~CAN_FMR_FINIT;
    CAN1->MCR &= ~CAN_MCR_INRQ;
    wait_bits(&CAN1->MSR, CAN_MSR_INAK, false, "CAN leaving init");
}

static void send_frame(const LabFrame *frame)
{
    wait_bits(&CAN1->TSR, CAN_TSR_TME0, true, "TX mailbox busy");
    CAN_TxMailBox_TypeDef *tx = &CAN1->sTxMailBox[0];
    tx->TDTR = frame->length;
    tx->TDLR = pack_word(frame->data);
    tx->TDHR = pack_word(frame->data + 4);
    tx->TIR = ((uint32_t)frame->id << 21) | 1u;
    wait_bits(&CAN1->TSR, CAN_TSR_RQCP0, true, "TX completion timeout");
    if (!(CAN1->TSR & CAN_TSR_TXOK0)) { stop_with_error("TX failed"); }
    CAN1->TSR = CAN_TSR_RQCP0;
}

static LabFrame read_frame(void)
{
    wait_bits(&CAN1->RF0R, CAN_RF0R_FMP0, true, "no frame in FIFO0");
    if (CAN1->RF0R & CAN_RF0R_FOVR0) { stop_with_error("FIFO0 overrun"); }
    CAN_FIFOMailBox_TypeDef *rx = &CAN1->sFIFOMailBox[0];
    if (rx->RIR & (CAN_RI0R_IDE | CAN_RI0R_RTR)) { stop_with_error("unexpected frame type"); }
    LabFrame frame;
    frame.id = (uint16_t)(rx->RIR >> 21);
    frame.length = (uint8_t)(rx->RDTR & 15u);
    unpack_word(rx->RDLR, frame.data);
    unpack_word(rx->RDHR, frame.data + 4);
    CAN1->RF0R = CAN_RF0R_RFOM0;
    return frame;
}

int main(void)
{
    board_init();
    can_init();
    for (unsigned index = 1; index <= 3; ++index) {
        LabFrame expected;
        frame_example(index, &expected);
        send_frame(&expected);
        LabFrame actual = read_frame();
        if (!frame_equal(&actual, &expected)) { stop_with_error("frame mismatch"); }
        log_text("RX id="); log_hex(actual.id, 3);
        log_text(" dlc="); log_uint(actual.length);
        for (unsigned i = 0; i < actual.length; ++i) {
            log_text(" "); log_hex(actual.data[i], 2);
        }
        log_text("\r\n");
    }
    log_text("PASS 3 frames\r\n");
    for (;;) { __WFI(); }
}
