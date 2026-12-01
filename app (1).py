
import streamlit as st
import serial
import pandas as pd

st.set_page_config(
    page_title="Aether Beacon",
    page_icon="🚨",
    layout="wide"
)

# Initialise dashboard storage
if "connection" not in st.session_state:
    st.session_state.connection = None

if "last_event" not in st.session_state:
    st.session_state.last_event = None

if "history" not in st.session_state:
    st.session_state.history = []

st.title("🚨 AETHER BEACON")
st.caption("Emergency LoRa Monitoring Gateway")

# Connection settings
st.sidebar.header("Receiver Connection")

port = st.sidebar.text_input(
    "COM Port",
    value="COM15"
)

if st.sidebar.button("Connect to Receiver"):
    try:
        st.session_state.connection = serial.Serial(
            port,
            115200,
            timeout=0.2
        )
        st.sidebar.success(f"Connected to {port}")
    except Exception as e:
        st.sidebar.error(str(e))

if st.sidebar.button("Disconnect"):
    if st.session_state.connection:
        st.session_state.connection.close()
        st.session_state.connection = None

# Live dashboard refresh
@st.fragment(run_every="1s")
def live_dashboard():

    connection = st.session_state.connection

    if connection and connection.is_open:

        while connection.in_waiting:
            line = connection.readline().decode(
                "utf-8", errors="replace"
            ).strip()

            if line.startswith("DASHBOARD,"):

                fields = line.split(",")

                if len(fields) != 13:
                    continue

                try:
                    event = {
                        "event": fields[1],
                        "type": fields[2],
                        "device": fields[3],
                        "message_id": fields[4],
                        "gps": fields[5],
                        "latitude": float(fields[6]),
                        "longitude": float(fields[7]),
                        "timestamp": fields[8],
                        "ack": fields[9],
                        "new": int(fields[10]),
                        "duplicates": int(fields[11]),
                        "invalid": int(fields[12])
                    }

                    st.session_state.last_event = event
                    st.session_state.history.insert(0, event)
                    st.session_state.history = (
                        st.session_state.history[:50]
                    )

                except (ValueError, IndexError):
                    continue

    if not connection or not connection.is_open:
        st.warning("Receiver disconnected. Connect using the sidebar.")
    else:
        st.success("Receiver connected and monitoring.")

    event = st.session_state.last_event

    if event:
        if event["type"] == "NEW":
            st.error("🚨 NEW EMERGENCY MESSAGE RECEIVED")
        else:
            st.warning("Duplicate emergency message received")

        st.subheader("Latest Emergency Message")

        col1, col2, col3 = st.columns(3)

        col1.metric("New Messages", event["new"])
        col2.metric("Duplicates", event["duplicates"])
        col3.metric("Invalid Packets", event["invalid"])

        col1, col2, col3 = st.columns(3)

        col1.write("**Device ID**")
        col1.write(event["device"])

        col2.write("**Message ID**")
        col2.write(event["message_id"])

        col3.write("**GPS Status**")
        col3.write(event["gps"])

        col1, col2 = st.columns(2)

        col1.write("**Latitude**")
        col1.write(f'{event["latitude"]:.6f}')

        col2.write("**Longitude**")
        col2.write(f'{event["longitude"]:.6f}')

        st.write("**GPS Timestamp (UTC)**")
        st.write(event["timestamp"])

        st.write("**Acknowledgement transmission**")
        st.write(event["ack"])

        if event["gps"] == "FIX":
            map_url = (
                "https://www.google.com/maps?q="
                f'{event["latitude"]},{event["longitude"]}'
            )
            st.link_button("Open GPS Location in Google Maps", map_url)

    else:
        st.info("Waiting for the first SOS message...")

    st.divider()
    st.subheader("Emergency Message History")

    if st.session_state.history:
        history_data = []

        for item in st.session_state.history:
            history_data.append({
                "Message ID": item["message_id"],
                "Type": item["type"],
                "GPS": item["gps"],
                "Latitude": item["latitude"],
                "Longitude": item["longitude"],
                "ACK": item["ack"],
                "Timestamp": item["timestamp"]
            })

        st.dataframe(
            pd.DataFrame(history_data),
            use_container_width=True,
            hide_index=True
        )
    else:
        st.write("No messages recorded yet.")

live_dashboard()
