import importlib.util
import struct
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'tools/read_rf_diagnostics.py'
s=importlib.util.spec_from_file_location('rf_diag',p)
m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
data=struct.pack('<7I8f3I6f4fI14f',0x32444752,3,5,1,2,3,4,*range(8),432000000,100,0x43210,*range(6),*range(4),1295,*range(14))
v=m.parse_snapshot(data)
assert v['max_valid_gain']==3 and v['frequency_hz']==432000000
assert v['sampled_gains_ref_refl_thru_ecal']==[0,1,2,3]
assert v['clip_mask']==4 and v['calibration_status']=='0x50f'
assert v['standards_load_open_short_thru_leak_open_leak_short_thru_refl'][-1]==(12.,13.)
try:
    m.parse_snapshot(data[:-1])
except RuntimeError:
    pass
else:
    raise AssertionError('short packet accepted')
