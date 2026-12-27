#include <stdexcept>
#include <cppunit/extensions/HelperMacros.h>
#include "../vgm.h"

class VGM_Writer_Test : public CppUnit::TestFixture
{
	CPPUNIT_TEST_SUITE(VGM_Writer_Test);
	CPPUNIT_TEST(test_vgm_output);
	CPPUNIT_TEST(test_long_tags);
	CPPUNIT_TEST(test_dac_data);
	CPPUNIT_TEST(test_dac_data_before_loop);
	CPPUNIT_TEST(test_dac_with_stream_data);
	CPPUNIT_TEST(test_empty_stream);
	CPPUNIT_TEST(test_datablock);
	CPPUNIT_TEST(test_no_loop);
	CPPUNIT_TEST(test_loop_from_start);
	CPPUNIT_TEST(test_loop_after_intro);
	CPPUNIT_TEST_SUITE_END();
public:
	void setUp()
	{
	}
	void tearDown()
	{
	}
	// VGM output will need to be verified manually as few asserts have been made on the output
	// right now we verify that allocations won't fail
	void test_vgm_output()
	{
		auto vgm = VGM_Writer("", 0x51, 0x80);
		vgm.poke32(0x2C, 7670454); // YM2612
		vgm.poke32(0x0C, 3579575); // SegaPSG
		vgm.poke16(0x28, 0x0009);
		vgm.poke8(0x2A, 0x10);
		vgm.poke8(0x2B, 0x03);
		vgm.write(0x50, 0, 0, 0x9f); // Mute PSG
		vgm.write(0x50, 0, 0, 0xbf);
		vgm.write(0x50, 0, 0, 0xdf);
		vgm.write(0x50, 0, 0, 0xff);
		vgm.write(0x52, 0, 0x2b, 0x80); // FM dac enable
		for(int i=0; i<1000000; i++)
		{
			// write a sawtooth waveform
			vgm.write(0x52, 0, 0x2a, (i & 0xff)); // FM dac data
			vgm.delay(1.5);
		}
		vgm.stop();
		vgm.write_tag();
		// verify sample count (1.5*1000000)
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1500000, vgm.peek32(0x18));
	}
	// The commands and data after the header, up to the end
	std::vector<uint8_t> body(VGM_Writer& vgm)
	{
		auto bytes = vgm.get_buffer();
		return std::vector<uint8_t>(bytes.begin() + 0x80, bytes.end());
	}
	void test_dac_data()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.write(0x52, 0, 0x2a, 0x11);
		vgm.delay(2.5);
		vgm.write(0x52, 0, 0x2a, 0x22);
		vgm.write(0x50, 0, 0, 0x9f); // at the same time
		vgm.delay(2.5);
		vgm.write(0x52, 0, 0x2a, 0x33);
		vgm.set_loop();
		vgm.delay(3);
		vgm.write(0x52, 1, 0x2a, 0x44); // not the DAC
		vgm.write(0x52, 0, 0x2a, 0x55);
		vgm.delay(15);
		vgm.write(0x52, 0, 0x2a, 0x66);
		vgm.delay(16);
		vgm.stop();
		std::vector<uint8_t> expected = {
			0x67, 0x66, 0x00, 5, 0, 0, 0, 0x11, 0x22, 0x33, 0x55, 0x66,
			0x82, 0x80, 0x50, 0x9f, 0x72, 0x80,
			0xe0, 3, 0, 0, 0, // the loop
			0x72, 0x53, 0x2a, 0x44, 0x8f, 0x80, 0x7f, 0x66
		};
		CPPUNIT_ASSERT(expected == body(vgm));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0x80 + 18, 0x1c + vgm.peek32(0x1c));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 39, vgm.peek32(0x18));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 34, vgm.peek32(0x20));
		uint32_t end = vgm.get_position();
		vgm.write_tag();
		CPPUNIT_ASSERT_EQUAL(end, 0x14 + vgm.peek32(0x14));
	}
	void test_dac_data_before_loop()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.write(0x52, 0, 0x2a, 0x11);
		vgm.delay(1);
		vgm.set_loop();
		vgm.delay(1);
		vgm.stop();
		std::vector<uint8_t> expected = {0x67, 0x66, 0x00, 1, 0, 0, 0, 0x11, 0x81, 0x70, 0x66};
		CPPUNIT_ASSERT(expected == body(vgm));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0x80 + 9, 0x1c + vgm.peek32(0x1c));
	}
	void test_dac_with_stream_data()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		const uint8_t data[1] = {0x80};
		vgm.datablock(0, 1, data, 1);
		vgm.write(0x52, 0, 0x2a, 0x11);
		vgm.delay(1);
		vgm.stop();
		std::vector<uint8_t> expected = {
			0x67, 0x66, 0x00, 1, 0, 0, 0, 0x80, 0x52, 0x2a, 0x11, 0x70, 0x66
		};
		CPPUNIT_ASSERT(expected == body(vgm));
	}
	void test_empty_stream()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.datablock(0, 0, nullptr, 0x1000);
		vgm.dac_setup(0, 2, 0, 0x2a, 0);
		vgm.stop();
		CPPUNIT_ASSERT(std::vector<uint8_t>{0x66} == body(vgm));
		auto vgm2 = VGM_Writer("", 0x61, 0x80);
		const uint8_t data[1] = {0x80};
		vgm2.datablock(0, 1, data, 0x1000);
		vgm2.dac_setup(0, 2, 0, 0x2a, 0);
		vgm2.stop();
		std::vector<uint8_t> expected = {
			0x67, 0x66, 0x00, 1, 0, 0, 0, 0x80, 0x90, 0, 2, 0, 0x2a, 0x91, 0, 0, 1, 0, 0x66
		};
		CPPUNIT_ASSERT(expected == body(vgm2));
	}
	void test_datablock()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		const uint8_t data[2] = {0x11, 0x22};
		vgm.datablock(0x00, 2, data, 0x1000, -1, 0, 0x30);
		vgm.datablock(0x81, 2, data, 0x1000, -1, 0, 0x30);
		std::vector<uint8_t> expected = {
			0x67, 0x66, 0x00, 2, 0, 0, 0, 0x11, 0x22,
			0x67, 0x66, 0x81, 10, 0, 0, 0, 0x00, 0x10, 0, 0, 0x30, 0, 0, 0, 0x11, 0x22
		};
		CPPUNIT_ASSERT(expected == body(vgm));
	}
	void test_long_tags()
	{
		std::string text(300, 'x');
		auto vgm = VGM_Writer("");
		while(vgm.get_position() < 99900)
			vgm.write(0x50, 0, 0, 0x9f);
		vgm.stop();
		vgm.write_tag({text, text, text, text, text, text, text, text, text, text, text});
		// 11 strings of 256 characters and a terminator
		uint32_t tag = 0x14 + vgm.peek32(0x14);
		CPPUNIT_ASSERT_EQUAL((uint32_t) 11 * 257 * 2, vgm.peek32(tag + 8));
		CPPUNIT_ASSERT_EQUAL(tag + 12 + 11 * 257 * 2, vgm.get_position());
		for(int i = 1; i <= 11; i++)
			CPPUNIT_ASSERT_EQUAL((uint16_t) 0, vgm.peek16(tag + 12 + i * 257 * 2 - 2));
	}
	void test_no_loop()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.write(0x50, 0, 0, 0x90);
		vgm.delay(1000);
		vgm.stop();
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0, vgm.peek32(0x1c));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0, vgm.peek32(0x20));
	}
	void test_loop_from_start()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.set_loop();
		vgm.write(0x50, 0, 0, 0x90);
		vgm.delay(1000);
		vgm.stop();
		CPPUNIT_ASSERT_EQUAL((uint32_t) 0x80 - 0x1c, vgm.peek32(0x1c));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1000, vgm.peek32(0x20));
	}
	void test_loop_after_intro()
	{
		auto vgm = VGM_Writer("", 0x61, 0x80);
		vgm.write(0x50, 0, 0, 0x90);
		vgm.delay(300);
		vgm.set_loop();
		vgm.write(0x50, 0, 0, 0x9f);
		vgm.delay(1000);
		vgm.stop();
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1300, vgm.peek32(0x18));
		CPPUNIT_ASSERT_EQUAL((uint32_t) 1000, vgm.peek32(0x20));
	}
};

CPPUNIT_TEST_SUITE_REGISTRATION(VGM_Writer_Test);

