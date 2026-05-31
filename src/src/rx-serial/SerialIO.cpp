#include "SerialIO.h"

void SerialIO::setFailsafe(bool failsafe)
{
    this->failsafe = failsafe;
}

void SerialIO::processSerialInput()
{
    auto maxBytes = getMaxSerialReadSize();
    uint8_t buffer[maxBytes];
    auto size = min(_inputPort->available(), maxBytes);
    _inputPort->readBytes(buffer, size);
    processBytes(buffer, size);
}

void SerialIO::sendQueuedData(uint32_t maxBytesToSend)
{
    uint32_t bytesWritten = 0;

    while (_fifo.size() > _fifo.peek() && (bytesWritten + _fifo.peek()) < maxBytesToSend)
    {
        _fifo.lock();
        uint8_t OutPktLen = _fifo.pop();
        // Verify the FIFO actually contains OutPktLen bytes before reading.
        // A corrupted length prefix (FIFO underrun) would cause popBytes to
        // flush the queue and leave OutData uninitialised; guard here to avoid
        // transmitting stack garbage to the serial port.
        if (_fifo.size() < OutPktLen)
        {
            _fifo.unlock();
            break;
        }
        uint8_t OutData[OutPktLen];
        _fifo.popBytes(OutData, OutPktLen);
        _fifo.unlock();
        noInterrupts();
        this->_outputPort->write(OutData, OutPktLen); // write the packet out
        interrupts();
        bytesWritten += OutPktLen;
    }
}
