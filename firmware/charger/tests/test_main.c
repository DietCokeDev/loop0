/* src/main.c itself on this computer: its pins, clock, watchdog, ADC and I2C lines against a model of the CH32V003 around it and of
 * the ST25R3916B, bit by bit on the bus. The model is ours, from the two datasheets; it is no proof that a real board works. */
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ch32fun.h"
#define main pack_main
#include "../src/main.c"
#undef main
#include "link_sim.h"

/* ---- the world */
static double us, end_us;                /* time */
static double load = 8, metal, cell = 3.9;  /* mA in the band, mW in metal at 5.1 V, volts */
static double opa_offset, opa_stuck = -1, opa_stuck_at; /* volts at the input; volts at a dead output, from that moment on */
static bool band = true, usb, chg, sda_stuck, coil_dead;
static int nak = -1, acks;               /* the transmitter swallows its nak-th acknowledge; how many it has given */
static bool after_hang;                  /* the last reset came from the watchdog */
/* ---- what the test looks at */
static double field_us, sleep_us, feed_gap;
static jmp_buf stop;
static bool pin[64];

struct m_exten m_exten; struct m_afio m_afio; struct m_exti m_exti; struct m_pwr m_pwr; struct m_pfic m_pfic;
static struct m_iwdg w; static struct m_rcc r; static struct m_adc a; static struct m_syst y;
static bool wdt_on; static double fed;
static uint8_t reg_a[64]; static double boost_at, clock_at;

static void pass(double t) { us += t; if (pin[PIN_BOOST] && (reg_a[R_OP] & 0x88) == 0x88) field_us += t; }
static void check_time(void)
{
	double lim = (w.PSCR == 6 ? 256 : 4) * (w.RLDR + 1) / 0.150; /* us, with the fastest LSI clock, table 3-12 */

	if (wdt_on && w.PSCR == 0 && us - fed > feed_gap) feed_gap = us - fed;
	if (wdt_on && us - fed > lim) longjmp(stop, 2);
	if (us > end_us) longjmp(stop, 1);
}
struct m_iwdg *m_iwdg(void)
{
	if (w.CTLR == CTLR_KEY_Enable) wdt_on = true;
	if (w.CTLR == CTLR_KEY_Enable || w.CTLR == CTLR_KEY_Reload) { fed = us; w.CTLR = 0; }
	pass(.1);
	return &w;
}
struct m_rcc *m_rcc(void)
{
	if (r.RSTSCKR & RCC_RMVF) r.RSTSCKR &= ~RCC_IWDGRSTF;
	if (r.RSTSCKR & RCC_LSION) r.RSTSCKR |= RCC_LSIRDY;
	return &r;
}
static int drive_now(void) { int d = 0; while (d < 3 && LK_REG[d] < (reg_a[R_REG] >> 3 & 15)) d++; return d; }
static double driver_ma(void)
{
	if (!pin[PIN_BOOST] || !(reg_a[R_OP] & 0x80)) return 0;
	if (!(reg_a[R_OP] & 8)) return 8; /* clock and regulators, no field: part of the zero */
	int d = drive_now(), k = 0;
	double v = 3.6 + LK_REG[d] * .1;

	while (k < 4 && load > LOAD_MA[k + 1]) k++;
	double f = (load - LOAD_MA[k]) / (LOAD_MA[k + 1] - LOAD_MA[k]);

	f = f < 0 ? 0 : f;
	return 8 + (LINK_MA10[0][d][k] + f * (LINK_MA10[0][d][k + 1] - LINK_MA10[0][d][k])) / 10 + metal * v / 5.1 / 5.1;
}
struct m_adc *m_adc(void)
{
	a.CTLR2 &= ~(ADC_RSTCAL | ADC_CAL);
	if (a.CTLR2 & ADC_SWSTART) {
		double v = 1.2;

		a.CTLR2 &= ~ADC_SWSTART;
		pass(42);
		if (a.RSQR3 == 7) {
			bool on = m_exten.EXTEN_CTR & EXTEN_OPA_EN;

			v = on ? 32 * ((pin[PIN_BOOST] ? 5.28 / 221 : 0) + opa_offset + driver_ma() / 1000 * .22 * 220 / 221) : 0;
			v = opa_stuck >= 0 && us >= opa_stuck_at ? opa_stuck : v;
			v = v < 0 ? 0 : v > cell - .036 ? cell - .036 : v;
		}
		a.RDATAR = (uint32_t)(v / cell * 1023 + .5);
		a.STATR = ADC_EOC;
	}
	return &a;
}
struct m_syst *m_syst(void) { pass(1); m_iwdg(); check_time(); y.CNT = (uint32_t)(uint64_t)(us * 3); return &y; }
void Delay_Us(int n) { pass(n); m_iwdg(); check_time(); }
void __WFE(void)
{
	double t = 61440. * (m_pwr.AWUWR + 1) / .150;

	if (pin[PIN_BOOST]) longjmp(stop, 3);
	m_iwdg(); pass(t); sleep_us += t; check_time();
}

/* ---- the ST25R3916B as an I2C target (DS13541 4.3.4) */
static bool scl_was = true, sda_was = true, drives = true; /* its open drain output: true = lets go */
static enum { REST, TAKES, GIVES } bus;
static int bits, shift, place; static bool space_b, reads; static uint8_t reg;
static bool chip_on(void) { return pin[PIN_BOOST] && us - boost_at > 3000; }
static bool takes(uint8_t b) /* a whole byte came in; true = acknowledge */
{
	if (place == 0) {
		reads = b & 1; place = 1;
		if (!reads) space_b = false;
		return b >> 1 == TX_ADDR;
	}
	if (place == 1) {
		if (b == 0xFB) { space_b = true; return true; }
		if (b == C_DEFAULT) memset(reg_a, 0, sizeof reg_a);
		if (b == C_AMP) reg_a[R_ADC] = coil_dead ? 0 : (uint8_t)LINK_AMP[0][drive_now()][1];
		if (b < 0xC0) { reg = b & 63; place = b & 0x40 ? 3 : 2; }
		return true;
	}
	if (place == 2) {
		if (reg == R_OP && (b & 0x80) && !(reg_a[R_OP] & 0x80)) clock_at = us;
		reg_a[reg++ & 63] = b;
	}
	return true;
}
static int gives(void)
{
	if (space_b) return reg == R_REG && driver_ma() >= 350;
	if (reg == R_AUX) return (reg_a[R_OP] & 0x80) && us - clock_at > 700 ? 0x10 : 0;
	return reg_a[reg & 63];
}
static void lines_moved(void)
{
	bool scl = pin[PIN_SCL], ours = pin[PIN_SDA], sda = !sda_stuck && ours && drives;

	if (!chip_on()) {
		drives = true; bus = REST;
	} else if (scl_was && scl && sda_was != ours) { /* start or stop */
		bus = ours ? REST : TAKES; bits = shift = 0; drives = true;
		if (!ours) place = 0;
	} else if (!scl_was && scl && bus != REST) {
		if (bus == TAKES && bits < 8) shift = shift << 1 | sda;
		bits++;
	} else if (scl_was && !scl && bus == TAKES && bits == 8) {
		bool ok = takes((uint8_t)shift) && acks++ != nak;

		drives = !ok;
		if (!ok) bus = REST;
	} else if (scl_was && !scl && bus == TAKES && bits == 9) {
		drives = true; bits = shift = 0;
		if (reads) { bus = GIVES; shift = gives(); drives = shift >> 7 & 1; }
	} else if (scl_was && !scl && bus == GIVES) {
		drives = bits < 8 ? shift >> (7 - bits) & 1 : true;
		if (bits == 9) bus = REST;
	} else if (scl_was && !scl && bus == REST) {
		drives = true;
	}
	scl_was = scl; sda_was = ours;
}
void funDigitalWrite(int p, int v)
{
	pass(.5);
	if (p == PIN_BOOST && v && !pin[p]) { boost_at = us; memset(reg_a, 0, sizeof reg_a); }
	pin[p] = v;
	if (p == PIN_BOOST && !v) memset(reg_a, 0, sizeof reg_a);
	if (p == PIN_SDA || p == PIN_SCL) lines_moved();
}
int funDigitalRead(int p)
{
	pass(.5);
	switch (p) {
	case PIN_SDA: return !sda_stuck && pin[p] && drives;
	case PIN_BAND_N: return !band;
	case PIN_BTN_N: case PIN_FULL_N: return 1;
	case PIN_USB: return usb;
	case PIN_CHG_N: return !chg;
	default: return pin[p];
	}
}
void funPinMode(int p, int m) { (void)p; (void)m; }

/* ---- the cases. main() keeps its state in statics and never returns, so every case is a process of its own */
static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static bool power_up(double ms) /* true = ran to the end of the time; false = the watchdog bit, or asleep with the booster on */
{
	end_us = ms * 1000; pin[PIN_SDA] = pin[PIN_SCL] = true; r.RSTSCKR = after_hang ? RCC_IWDGRSTF : 0;
	int why = setjmp(stop);

	if (!why) pack_main();
	return why == 1;
}
static bool sending(void) { return pin[PIN_BOOST] && reg_a[R_OP] == 0x88 && !pin[PIN_ERR]; }
/* a normal start: the registers, the field at the lowest drive, and the watchdog fed in time (4 x 3200 / 150 kHz = 85 ms at worst) */
static void start(int k) { (void)k; CHECK(power_up(1500) && sending() && reg_a[R_IO1] == 0x07 && reg_a[R_IO2] == 0x04 && reg_a[R_REG] == 0x80); CHECK(feed_gap < 50000); }
/* the amplifier's worst offset and a nearly empty cell */
static void offset(int k) { opa_offset = k * .013; cell = 3.52; load = 14; CHECK(power_up(4000) && field_us > 3e6 && sending()); }
static void metal_first(int k) { (void)k; metal = 700; CHECK(power_up(20000) && !pin[PIN_BOOST] && field_us < 1.5e6); }
static void bus_stuck(int k) { (void)k; sda_stuck = true; CHECK(power_up(20000) && !pin[PIN_BOOST] && field_us == 0); }
/* the amplifier is dead at the bottom (0) or the top (1), with 1.5 W of metal in the slot: no field at all */
static void amp_dead(int k) { opa_stuck = k * 10; metal = 1500; CHECK(power_up(60000) && field_us == 0 && !pin[PIN_BOOST]); }
/* it dies at its resting voltage while the field is on */
static void amp_dies(int k) { (void)k; opa_stuck = .76; opa_stuck_at = 5e6; metal = 300; CHECK(power_up(20000) && !pin[PIN_BOOST] && field_us < 5e6); }
static void coil_reading_dead(int k) { (void)k; coil_dead = true; CHECK(power_up(20000) && !pin[PIN_BOOST] && field_us < 5e5); }
/* one lost acknowledge, whichever: the pack still sends, at the drive it believes in */
static void one_nak(int k) { nak = k; load = 14; CHECK(power_up(3700) && sending() && reg_a[R_REG] == (0x80 | LK_REG[1] << 3)); if (k < 0) CHECK(acks > 700); }
/* after a watchdog reset a minute without field, 51 s with the fastest sleep clock. The cause is forgotten, so the next reset is judged by itself */
static void hung(int k) { after_hang = true; CHECK(power_up(k ? 80000 : 48000)); CHECK(k ? field_us > 5e6 && pin[PIN_BOOST] : field_us == 0); CHECK(!(r.RSTSCKR & RCC_IWDGRSTF)); }
/* USB in: its charger charges (1), or rests because the cell is too hot or too cold (0) */
static void on_usb(int k) { usb = true; chg = k; CHECK(power_up(20000)); CHECK(k ? field_us > 15e6 && sending() : field_us < 3e6 && !pin[PIN_BOOST]); }
/* off the band: asleep nearly all the time, never a volt on the transmitter */
static void off_band(int k) { (void)k; band = false; CHECK(power_up(600000) && field_us == 0 && boost_at == 0 && sleep_us > 580e6); }
/* a drive that is not in the table, which charger_sm.c never gives: the lowest voltage, not the highest */
static void bad_drive(int k)
{
	struct tx t = {.step = 10, .zero = 7600};
	struct ch_out o = {.boost = true, .rf = true, .drive = (uint8_t)k};
	struct ch_in i = {.cell_mv = 3900};

	CHECK(power_up(1500) && sending());
	end_us = 1e12; reg_a[R_REG] = 0xF8;
	tx_step(&t, &o, &i);
	CHECK(reg_a[R_REG] == (0x80 | LK_REG[0] << 3) && t.rf);
}
static void one(void (*f)(int), int k)
{
	int p[2], v[2] = {0, 1};

	fflush(stdout);
	if (pipe(p)) { fails++; return; }
	if (!fork()) {
		checks = fails = 0; f(k); fflush(stdout);
		v[0] = checks; v[1] = fails;
		_exit(write(p[1], v, sizeof v) != sizeof v);
	}
	close(p[1]);
	if (read(p[0], v, sizeof v) != sizeof v) printf("FAIL a case died\n");
	close(p[0]); wait(0);
	checks += v[0]; fails += v[1];
}
int main(void)
{
	one(start, 0);
	for (int k = -1; k <= 1; k++) one(offset, k);
	one(metal_first, 0); one(bus_stuck, 0); one(amp_dead, 0); one(amp_dead, 1); one(amp_dies, 0); one(coil_reading_dead, 0);
	for (int k = -1; k < 700; k += k < 40 ? 1 : 7) one(one_nak, k);
	one(hung, 0); one(hung, 1); one(on_usb, 0); one(on_usb, 1); one(off_band, 0);
	one(bad_drive, LK_DRIVES); one(bad_drive, 255);
	printf("main.c: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
