#!/usr/bin/python3.10

import serial
import sys
import re
import crc
from xmodem import XMODEM
from time import sleep
import argparse
import logging

#define CONTROL_ENCODER_SW7_VAR4_CC    (2) // Right, SW11_pos1, SW8_pos1, button_ON
#define CONTROL_ENCODER_SW7_VAR4_DATA  (65)
var = ['CC', 'DATA']

sw7_prm = {"SW7": [f'VAR{i}_{j}' for i in range(0, 48) for j in var]}
sw9_prm = {"SW9": [f'VAR{i}_{j}' for i in range(0, 48) for j in var]}
sw10_prm = {"SW10": [f'VAR{i}_{j}' for i in range(0, 48) for j in var]}
sw1_prm = {"SW1": [f'VAR{i}_{j}' for i in range(0, 24) for j in var]}
sw2_prm = {"SW2": [f'VAR{i}_{j}' for i in range(0, 24) for j in var]}
sw3_prm = {"SW3": [f'VAR{i}_{j}' for i in range(0, 24) for j in var]}
sw4_prm = {"SW4": [f'VAR{i}_{j}' for i in range(0, 24) for j in var]}
sw5_prm = {"SW5": [f'VAR{i}_{j}' for i in range(0, 24) for j in var]}
sw6_prm = {"SW6": [f'VAR{i}_{j}' for i in range(0, 24) for j in var]}
sw7_1_prm = {"SW7_1": [f'VAR{i}_{j}' for i in range(0, 24) for j in var]}


prm_list = [sw7_prm, sw9_prm, sw10_prm, sw1_prm, sw2_prm, sw3_prm, sw4_prm, sw5_prm, sw6_prm, sw7_1_prm]

s = serial.Serial(port='/dev/ttyUSB0', baudrate=115200, bytesize=8, parity='N', stopbits=1, timeout=None, xonxoff=0, rtscts=0)


class Panel():
	def __init__(self):
		self.parser = argparse.ArgumentParser(prog='EncoderPanel',
                    					 description='Download firmware, upload configuration panel',
                    					 epilog='')
		self.parser.add_argument('upload',
					  		choices=['fw', 'config', 'cfg'],
							dest='target')
		self.parser.add_argument('--file', '-f', dest="file", required=True)
		self.parser.add_argument('--verbose', '-v', dest="verbose", action='count', default=0)
		self.logger = logging.getLogger(__name__)

	def get_prm(self, sw_num, var_num, data_in):
		for line in data_in:
			if f'CONTROL_ENCODER_{sw_num}' in line and f'_{var_num}' in line:
				# print(line)
				match = re.findall(r'#define.+CONTROL_ENCODER_SW.+\((\d+)\)', line)
				if len(match) > 0:
					# print(match[0])
					return int(match[0])
				else:
					self.logger.error(f'ERROR: wrong cfg file format in "{line}"')
					exit(1)

	def getc(self, size, timeout=1):
		return s.read(size)

	def putc(self, data, timeout=1):
		s.write(data)

	def upload_fw(self):
		pass

	def upload_cfg(self, args):
		self.logger.info("Upload panel configurations")
		data_out = bytearray()
		with open(args.file, 'r') as f, open('panel_cfg.bin', 'wb+') as f_out:
			data_cfg = f.read()
			for item in prm_list:
				sw, params = list(item.items())[0]
				for prm in params:
					b = self.get_prm(sw, prm, data_cfg.split('\n'))
					f_out.write(b.to_bytes(1, 'big'))
					data_out.append(b)
			cal_crc = crc.ExpsasCRC.calculate_pmc_crc32(data_out)
			print(hex(cal_crc))
			print(cal_crc.to_bytes(4, 'big'))
			data_out = b''.join([data_out, cal_crc.to_bytes(4, 'big')])
			print(data_out)
			f_out.write(cal_crc.to_bytes(4, 'little'))

			# s.open()
			s.write(b'cfg set file\r')
			sleep(2)
			s.read_all()
			modem = XMODEM(self.getc, self.putc)
			# f = open('file.txt', 'rb')
			# s.write(b'cfg set file\r')
			f_out.seek(0)
			# write len
			payload = f_out.read()
			len_payload = len(payload) - 4
			self.logger.debug(f'Len payload: {len_payload}')
			f_out.seek(0)
			f_out.write(payload)
			f_out.seek(0)
			print(modem.send(f_out))
			s.close()

	def dispatcher(self):
		args = self.parser.parse_args()

		if hasattr(args, "verbose"):
			level = args.verbose

			if level > 1:
				level = 1

			level_to_verb = {
                -3: logging.logger.critical,
                -2: logging.logger.error,
                -1: logging.logger.warning,
                0: logging.logger.info,
                1: logging.logger.debug,
            }
			
			if level in level_to_verb:
				self.logger.setLevel(level=level)
			else:
				self.logger.setLevel(level=0)
				
		if args.target == "fw":
			pass
		elif args.target == "config":
			self.upload_cfg(args)




if __name__ == "__main__":
	panel = Panel()
	panel.dispatcher()