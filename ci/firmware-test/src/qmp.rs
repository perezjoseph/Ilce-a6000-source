use anyhow::{bail, ensure, Context, Result};
use serde_json::{json, Value};
use std::io::{BufRead, BufReader, Read, Write};
use std::os::unix::net::UnixStream;
use std::path::Path;
use std::time::{Duration, Instant};

pub struct Monitor {
    socket: BufReader<UnixStream>,
    id: u64,
    deadline: Instant,
}

impl Monitor {
    pub fn new(socket: UnixStream, deadline: Instant) -> Result<Self> {
        let mut monitor = Self {
            socket: BufReader::new(socket),
            id: 0,
            deadline,
        };
        ensure!(
            monitor.read_message()?.get("QMP").is_some(),
            "missing QMP greeting"
        );
        monitor.command("qmp_capabilities", json!({}))?;
        Ok(monitor)
    }

    fn timeout(&self) -> Result<Duration> {
        let left = self.deadline.saturating_duration_since(Instant::now());
        ensure!(!left.is_zero(), "firmware test deadline reached");
        Ok(left.min(Duration::from_secs(10)))
    }

    fn read_message(&mut self) -> Result<Value> {
        self.socket
            .get_ref()
            .set_read_timeout(Some(self.timeout()?))?;
        let mut line = Vec::new();
        // QMP messages for these commands are small; events are newline delimited.
        self.socket
            .by_ref()
            .take(64 * 1024)
            .read_until(b'\n', &mut line)?;
        ensure!(
            line.last() == Some(&b'\n'),
            "truncated or oversized QMP response"
        );
        Ok(serde_json::from_slice(&line)?)
    }

    pub fn command(&mut self, name: &str, args: Value) -> Result<Value> {
        self.id += 1;
        let message = json!({"execute":name, "arguments":args, "id":self.id});
        self.socket
            .get_ref()
            .set_write_timeout(Some(self.timeout()?))?;
        let stream = self.socket.get_mut();
        serde_json::to_writer(&mut *stream, &message)?;
        stream.write_all(b"\n")?;
        loop {
            let reply = self
                .read_message()
                .with_context(|| format!("waiting for QMP {name}"))?;
            if reply.get("event").is_some() {
                continue;
            }
            ensure!(
                reply["id"].as_u64() == Some(self.id),
                "unexpected QMP reply for {name}"
            );
            if let Some(err) = reply.get("error") {
                bail!("QMP {name} failed: {err}");
            }
            return reply
                .get("return")
                .cloned()
                .context("missing QMP return value");
        }
    }

    pub fn screenshot(&mut self, path: &Path) -> Result<()> {
        self.command(
            "screendump",
            json!({"device":"vph","head":0,"filename":path}),
        )?;
        Ok(())
    }

    pub fn guest_cpu_time(&mut self) -> Result<Duration> {
        // The runner uses -icount shift=0: each executed instruction counts as 1 ns.
        let reply = self.command("query-replay", json!({}))?;
        let instructions = reply["icount"].as_u64().context("missing QEMU icount")?;
        Ok(Duration::from_nanos(instructions))
    }

    pub fn tap(&mut self, key: &str) -> Result<()> {
        // QEMU holds and releases the camera button on its guest clock. A host
        // sleep can be shorter than one guest poll on a busy Actions runner.
        self.command(
            "send-key",
            json!({"keys":[{"type":"qcode","data":key}],"hold-time":150}),
        )?;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn guest_clock_advances_only_with_qemu_instruction_count() {
        let (client, mut server) = UnixStream::pair().unwrap();
        let icount = 12_345_678_901_u64;
        let elapsed_ns = 150_000_000;
        writeln!(server, "{}", json!({"QMP": {}})).unwrap();
        let replies = [
            json!({}),
            json!({"mode": "none", "icount": icount}),
            json!({"mode": "none", "icount": icount}),
            json!({"mode": "none", "icount": icount + elapsed_ns}),
            json!({"mode": "none"}),
        ];
        for (index, reply) in replies.into_iter().enumerate() {
            writeln!(server, "{}", json!({"id": index + 1, "return": reply})).unwrap();
        }

        let mut monitor = Monitor::new(client, Instant::now() + Duration::from_secs(5)).unwrap();
        let start = monitor.guest_cpu_time().unwrap();
        assert_eq!(start, Duration::from_nanos(icount));
        assert_eq!(monitor.guest_cpu_time().unwrap(), start);
        assert_eq!(
            monitor.guest_cpu_time().unwrap() - start,
            Duration::from_millis(150)
        );
        assert!(monitor.guest_cpu_time().is_err());
        drop(monitor);

        let mut requests = BufReader::new(server).lines();
        for command in std::iter::once("qmp_capabilities").chain(["query-replay"; 4]) {
            let request: Value = serde_json::from_str(&requests.next().unwrap().unwrap()).unwrap();
            assert_eq!(request["execute"], command);
        }
        assert!(requests.next().is_none());
    }

    #[test]
    fn events_do_not_satisfy_commands_and_errors_fail_the_test() {
        let (client, server) = UnixStream::pair().unwrap();
        let task = std::thread::spawn(move || {
            let mut io = BufReader::new(server);
            writeln!(io.get_mut(), "{}", json!({"QMP":{}})).unwrap();
            for id in 1..=2 {
                let mut line = String::new();
                io.read_line(&mut line).unwrap();
                let request: Value = serde_json::from_str(&line).unwrap();
                assert_eq!(request["id"], id);
                writeln!(io.get_mut(), "{}", json!({"event":"RESET"})).unwrap();
                let result = if id == 1 {
                    json!({"id":id,"return":{}})
                } else {
                    json!({"id":id,"error":{"desc":"test failure"}})
                };
                writeln!(io.get_mut(), "{result}").unwrap();
            }
        });
        let mut monitor = Monitor::new(client, Instant::now() + Duration::from_secs(5)).unwrap();
        assert!(monitor.command("screendump", json!({})).is_err());
        task.join().unwrap();
    }
}
