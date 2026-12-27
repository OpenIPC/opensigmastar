#!/bin/sh
# incs.sh <source directory> <module>: the include path of a module
K=$1; m=$2; r=""; l=""; for d in $K/interface/include; do r="$r -I$d"; done
[ $m = debug ] && r="$r $(find $K/interface/include/debug $K/impl/debug -type d -printf '-I%p ')"
for d in $(find $K/impl/$m $K/interface/src/$m -name '*.h' -printf '%h\n' 2>/dev/null | sort -u); do case $d in */riscv_fw*) l="$l -I$d";; *) r="$r -I$d";; esac; done
case $m in ai|ao) r="$r -I$K/impl/aio/hal_common";; aio) r="$r -I$K/init/aio";; ipu|ive) r="$r -I$K/init/$m";; esac
r="$r $(find $K/interface/include -mindepth 1 -type d ! -name debug -printf '-I%p ') -I$K/impl/common/hal_common"
[ $m = sys ] || r="$r -I$K/impl/sys -I$K/impl/sys/hal_common"
case $m in disp|fb) r="$r -I$K/init/disp -I$K/impl/rgn/hal_common";; esac
[ $m = fb ] && r="$r -I$K/impl/disp -I$K/impl/disp/hal_common -I$K/impl/disp/hal_common/ifliegen"
[ $m = debug ] && for d in sensor vif isp scl rgn venc disp fb ive ai ao aio; do l="$l $(find $K/impl/$d -name '*.h' ! -path '*/riscv_fw*' -printf '-I%h\n' | sort -u | tr '\n' ' ')"; done
[ $m = debug ] && l="$l $(find $K/impl/venc -name '*.h' -path '*/riscv_fw*/software/*' -printf '-I%h\n' | sort -u | tr '\n' ' ')"
[ $m = debug ] && for d in scl rgn venc disp fb ive ai ao vdf ipu; do l="$l -I$K/init/$d"; done
[ $m = sys ] && r="$r -I$K/init/sys"
[ $m = venc ] && r="$r -I$K/impl/rgn/hal_common -I$K/init/venc"
[ $m = scl ] && r="$r -I$K/impl/rgn/hal_common -I$K/init/scl"
[ $m = isp ] && r="$r -I$K/init/isp -I$K/impl/vif/drv/pub -I$K/impl/vif/hal/pub -I$K/impl/vif/hal/chip/ifliegen -I$K/impl/sensor/drv/inc/sensorif -I$K/impl/sensor/mi/inc -I$K/impl/sensor/hal/pub -I$K/impl/sensor/hal/chip/ifliegen/inc"
[ $m = vif ] && r="$r -I$K/impl/sensor/drv/inc/sensorif -I$K/impl/sensor/hal/pub"
echo "$r $l"
