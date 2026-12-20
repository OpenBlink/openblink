# SPDX-License-Identifier: BSD-3-Clause
if Probe.hold
  raise "failed to lock" unless Blink.lock
  puts "VM fixture"
  until Blink.req_reload? && Probe.release_lock
    sleep_ms 10
  end
  raise "failed to unlock" unless Blink.unlock
else
  puts "VM fixture"
end
until Probe.done
  sleep_ms 10
end
